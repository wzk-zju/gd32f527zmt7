"""Small, idempotent corrections to EB 1.5.11 output; no replacement drivers.

Called automatically by EB's makefile.init hook, including after GUI generation.
Unrecognised upstream function layouts fail explicitly rather than guessing.
"""
from pathlib import Path
import re
import sys

ROOT = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else Path(__file__).resolve().parents[1]


def replace_once(text, before, after):
    if text.count(before) != 1:
        raise RuntimeError(f"EB template changed: expected one {before[:70]!r}")
    return text.replace(before, after, 1)


def function_span(text, name):
    match = re.search(r"(?:static )?(?:void|err_t|struct pbuf\s*\*)\s*" + name + r"\([^)]*\)\s*\{", text)
    if not match:
        raise RuntimeError(f"Missing generated function {name}")
    end, depth = match.end(), 1
    while depth:
        depth += (text[end] == "{") - (text[end] == "}")
        end += 1
    return match.start(), match.end(), end


def write(path, text):
    path.write_text(text, encoding="utf-8", newline="\r\n")


def patch_netconf(path):
    text = path.read_text()
    if "static void eb_netif_setup" in text:
        return
    text = replace_once(text, '#include "gd32f527_init.h"',
                        '#include "gd32f527_init.h"\n#include "../../src/bsp/peripheral/bsp_enet.h"')
    start, body, end = function_span(text, "lwip_stack_init")
    original = text[body:end - 1]
    original = replace_once(original, "    tcpip_init(NULL, NULL);", "    (void)arg;")
    # The complete generated address/netif setup remains here, on lwIP's core thread.
    replacement = ("/* EB compatibility: netif operations must execute on the TCP/IP thread. */\n"
                   "static void eb_netif_setup(void *arg)\n{" + original +
                   "    bsp_lan8720_attach(&g_mynetif);\n}\n\n"
                   "void lwip_stack_init(void)\n{\n"
                   "    tcpip_init(eb_netif_setup, NULL);\n}")
    text = text[:start] + replacement + text[end:]
    if "void dhcp_task(" in text:
        start, body, end = function_span(text, "dhcp_task")
        part = text[start:end]
        part = replace_once(part, "        switch(dhcp_state){",
                            "        LOCK_TCPIP_CORE();\n        switch(dhcp_state){")
        part = replace_once(part, "        vTaskDelay(250);",
                            "        UNLOCK_TCPIP_CORE();\n        vTaskDelay(pdMS_TO_TICKS(250U));")
        part = replace_once(part, "if(dhcp_client->tries > DHCP_TRIES_MAX_TIMES)",
                            "if(dhcp_client == NULL || dhcp_client->tries > DHCP_TRIES_MAX_TIMES)")
        text = text[:start] + part + text[end:]
    write(path, text)


def patch_ethernetif(path):
    text = path.read_text()
    if "/* EB compatibility: validate DMA ownership" in text:
        return
    text = replace_once(text, '#include "ethernetif.h"',
                        '#include "ethernetif.h"\n#include "../../src/bsp/peripheral/bsp_enet.h"')
    text = replace_once(text, "    enet_enable();",
                        "    bsp_lan8720_rx_irq_enable();\n    enet_enable();")
    start, body, end = function_span(text, "low_level_output")
    part = text[start:end]
    part = replace_once(part, "    SYS_ARCH_DECL_PROTECT(sr);", """    SYS_ARCH_DECL_PROTECT(sr);

    /* EB compatibility: validate DMA ownership and buffer bounds before copying. */
    if (!netif_is_link_up(netif)) return ERR_IF;
    if (p == NULL || p->tot_len > ENET_TXBUF_SIZE) return ERR_BUF;
    if ((dma_current_txdesc->status & ENET_TDES0_DAV) != 0U) return ERR_MEM;
    __DMB();""")
    part = replace_once(part, """        while((uint32_t)RESET != (dma_current_txdesc->status & ENET_TDES0_DAV)){
        }""", """        if ((dma_current_txdesc->status & ENET_TDES0_DAV) != 0U) {
            SYS_ARCH_UNPROTECT(sr);
            xSemaphoreGive(s_tx_semaphore);
            return ERR_MEM;
        }""")
    part = replace_once(part, "        reval = ENET_NOCOPY_FRAME_TRANSMIT(framelength);",
                        "        __DMB();\n        reval = ENET_NOCOPY_FRAME_TRANSMIT(framelength);")
    part = replace_once(part, """        while(1){
        }""", "        return ERR_IF;")
    text = text[:start] + part + text[end:]
    start, body, end = function_span(text, "low_level_input")
    part = text[start:end]
    part = replace_once(part, "    /* obtain the size", """    /* Never consume a descriptor that still belongs to DMA. */
    if ((dma_current_rxdesc->status & ENET_RDES0_DAV) != 0U) return NULL;
    __DMB();
    if ((dma_current_rxdesc->status & (ENET_RDES0_ERRS | ENET_RDES0_FDES | ENET_RDES0_LDES))
            != (ENET_RDES0_FDES | ENET_RDES0_LDES)) {
        ENET_NOCOPY_FRAME_RECEIVE();
        return NULL;
    }

    /* obtain the size""")
    part = replace_once(part, "    if (len > 0) {", """    if (len < 14U || len > ENET_RXBUF_SIZE) {
        ENET_NOCOPY_FRAME_RECEIVE();
        return NULL;
    }
    if (len > 0) {""")
    text = text[:start] + part + text[end:]
    text = replace_once(text,
                        "        if(pdTRUE == xSemaphoreTake(g_rx_semaphore, LOWLEVEL_INPUT_WAITING_TIME)){",
                        "        xSemaphoreTake(g_rx_semaphore, LOWLEVEL_INPUT_WAITING_TIME);\n        {")
    write(path, text)


if __name__ == "__main__":
    patch_netconf(ROOT / "LWIP/Src/netconf.c")
    patch_ethernetif(ROOT / "LWIP/Src/ethernetif.c")
    print("EB_PATCH_OK: native netconf.c and ethernetif.c compatibility fixes checked.")

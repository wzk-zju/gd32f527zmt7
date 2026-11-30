param(
    [string]$EbHome = 'C:\Program Files\GD32EB_v1.5.11_Rel\GD32EB',
    [string]$Project = (Split-Path $PSScriptRoot -Parent),
    [ValidateSet('Generate', 'Build', 'GenerateAndBuild')]
    [string]$Action = 'GenerateAndBuild',
    [string]$Configuration = 'GD ARM MCU Debug'
)
$ErrorActionPreference = 'Stop'
$Project = (Resolve-Path -LiteralPath $Project).Path
$EbHome = (Resolve-Path -LiteralPath $EbHome).Path
$eb = Join-Path $EbHome 'GD32EmbeddedBuilderc.exe'
$run = Join-Path $env:TEMP ('gd32-eb-headless-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $run | Out-Null
Write-Host "EB logs and isolated workspace: $run"

if ($Action -ne 'Build') {
    # EB 1.5.11 has a headless builder, but no registered code-generation application.
    # Load its native serializer and generator through a small temporary Eclipse bundle.
    # All Swing components stay unattached; no workbench/window is created.
    $java = (Get-ChildItem (Join-Path $EbHome 'plugins') -Recurse -Filter java.exe | Select-Object -First 1).FullName
    if (!$java) { throw 'Bundled Java runtime not found.' }
    $cache = Join-Path $env:LOCALAPPDATA 'gd32-eb-headless'
    New-Item -ItemType Directory -Path $cache -Force | Out-Null
    $ecj = Join-Path $cache 'ecj-3.33.0.jar'
    if (!(Test-Path -LiteralPath $ecj)) {
        Invoke-WebRequest 'https://repo.maven.apache.org/maven2/org/eclipse/jdt/ecj/3.33.0/ecj-3.33.0.jar' -OutFile $ecj
    }
    if ((Get-FileHash -LiteralPath $ecj -Algorithm SHA256).Hash -ne 'F7686C4960CF70C2EBC5C500A73A8CFC04541B730C18F1C5C21329889B137F45') {
        throw 'Eclipse compiler checksum mismatch.'
    }
    $bundle = Join-Path $run 'bundle'
    New-Item -ItemType Directory -Path (Join-Path $bundle 'META-INF') -Force | Out-Null
    $utf8 = New-Object System.Text.UTF8Encoding($false)
    $manifest = @"
Manifest-Version: 1.0
Bundle-ManifestVersion: 2
Bundle-Name: EB headless generation bridge
Bundle-SymbolicName: local.eb.headless;singleton:=true
Bundle-Version: 1.0.0
Require-Bundle: org.eclipse.core.runtime,org.eclipse.core.resources,org.eclipse.equinox.app
DynamicImport-Package: *
Bundle-RequiredExecutionEnvironment: JavaSE-11


"@
    [IO.File]::WriteAllText((Join-Path $bundle 'META-INF/MANIFEST.MF'), $manifest, $utf8)
    [IO.File]::WriteAllText((Join-Path $bundle 'plugin.xml'), '<plugin><extension point="org.eclipse.core.runtime.applications" id="generate"><application><run class="local.eb.Headless"/></application></extension></plugin>', $utf8)
    $classpath = ((Get-ChildItem (Join-Path $EbHome 'plugins') -Filter '*.jar').FullName -join ';')
    $source = Join-Path $PSScriptRoot 'eb-headless/Headless.java'
    $argsFile = Join-Path $run 'compile.args'
    [IO.File]::WriteAllText($argsFile, "-11`n-d`n`"$bundle`"`n-classpath`n`"$classpath`"`n`"$source`"`n", $utf8)
    & $java -jar $ecj "@$argsFile"
    if ($LASTEXITCODE -ne 0) { throw 'Headless bridge compilation failed.' }

    $config = Join-Path $run 'configuration'
    $simple = Join-Path $config 'org.eclipse.equinox.simpleconfigurator'
    New-Item -ItemType Directory -Path $simple -Force | Out-Null
    $homeUrl = $EbHome.Replace('\', '/')
    $configText = [IO.File]::ReadAllText((Join-Path $EbHome 'configuration/config.ini'))
    $configText = $configText.Replace('file\:plugins/', "file\:$homeUrl/plugins/")
    $configText = $configText.Replace('reference\:file\:org.eclipse', "reference\:file\:$homeUrl/plugins/org.eclipse")
    [IO.File]::WriteAllText((Join-Path $config 'config.ini'), $configText, $utf8)
    $pluginUri = ([uri](Join-Path $EbHome 'plugins')).AbsoluteUri.TrimEnd('/') + '/'
    $lines = Get-Content (Join-Path $EbHome 'configuration/org.eclipse.equinox.simpleconfigurator/bundles.info')
    $lines = $lines | ForEach-Object { if ($_.StartsWith('#')) { $_ } else { $_.Replace('plugins/', $pluginUri) } }
    $bundleUri = ([uri]$bundle).AbsoluteUri.TrimEnd('/') + '/'
    $lines += "local.eb.headless,1.0.0,$bundleUri,4,false"
    [IO.File]::WriteAllLines((Join-Path $simple 'bundles.info'), $lines, $utf8)
    $log = Join-Path $run 'generate.log'
    & $eb --launcher.suppressErrors -nosplash -consoleLog -configuration $config -data (Join-Path $run 'generate-workspace') -application local.eb.headless.generate $Project *> $log
    $exitCode = $LASTEXITCODE
    if ($exitCode -ne 0 -or !(Select-String -LiteralPath $log -SimpleMatch 'EB_GENERATION_RESULT=GENERATE_SUCESS' -Quiet)) {
        Get-Content -LiteralPath $log -Tail 60
        throw "EB generation failed ($exitCode): $log"
    }
    & python (Join-Path $PSScriptRoot 'eb_patch.py') $Project
    if ($LASTEXITCODE -ne 0) { throw 'EB compatibility patch failed.' }
    Write-Host "EB native code generation succeeded: $log"
}
if ($Action -ne 'Generate') {
    [xml]$projectXml = Get-Content -LiteralPath (Join-Path $Project '.project')
    $projectName = $projectXml.projectDescription.name
    $log = Join-Path $run 'build.log'
    & $eb --launcher.suppressErrors -nosplash -consoleLog -application org.eclipse.cdt.managedbuilder.core.headlessbuild -data (Join-Path $run 'build-workspace') -import $Project -no-indexer -cleanBuild "$projectName/$Configuration" *> $log
    $exitCode = $LASTEXITCODE
    if ($exitCode -ne 0 -or !(Select-String -LiteralPath $log -Pattern 'Build Finished\. 0 errors' -Quiet) -or (Select-String -LiteralPath $log -Pattern '(^|\s)(fatal )?error:|Build Failed|BUILD FAILED' -Quiet)) {
        Get-Content -LiteralPath $log -Tail 60
        throw "EB build failed ($exitCode): $log"
    }
    Write-Host "EB clean build succeeded: $log"
}

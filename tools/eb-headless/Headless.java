package local.eb;
import org.eclipse.equinox.app.*;
import org.eclipse.core.resources.*;
import org.eclipse.core.runtime.*;
import java.io.File;
public class Headless implements IApplication {
 static Class<?> cls(String b,String c)throws Exception {return Platform.getBundle(b).loadClass(c);}
 public Object start(IApplicationContext context)throws Exception {
  try {
   System.setProperty("java.awt.headless","true");
   String[] a=(String[])context.getArguments().get(IApplicationContext.APPLICATION_ARGS);
   File dir=new File(a[0]); IWorkspace ws=ResourcesPlugin.getWorkspace();
   IWorkspaceDescription wd=ws.getDescription(); wd.setAutoBuilding(false); ws.setDescription(wd);
   org.eclipse.core.runtime.preferences.InstanceScope.INSTANCE.getNode("org.eclipse.cdt.core")
       .put("indexerId","org.eclipse.cdt.core.nullIndexer");
   IProjectDescription pd=ws.loadProjectDescription(new Path(new File(dir,".project").getAbsolutePath()));
   pd.setLocation(new Path(dir.getAbsolutePath())); IProject p=ws.getRoot().getProject(pd.getName());
   if(!p.exists())p.create(pd,null); if(!p.isOpen())p.open(null);
   Class<?> vars=cls("com.gigadevice.venustool","com.gigadevice.venustool.GlobalVariables");
   Object v=vars.getMethod("getInstance").invoke(null); vars.getField("ProjectName").set(v,p.getName());
   Class<?> ser=cls("com.gigadevice.gdconfig.ui","com.gigadevice.gdconfig.ui.access.SerializeAccess_Template");
   Object loaded=ser.getMethod("DeserializeExtract",IProject.class).invoke(null,p);
   System.out.println("GDC_LOADED="+loaded); if(!Integer.valueOf(0).equals(loaded))return 2;
   vars.getField("ProjectName").set(v,p.getName());
   // The native generator reads clock controls. Bind lightweight, unattached
   // controls to the already loaded model without constructing the clock view,
   // whose listeners would recalculate defaults and modify the saved settings.
   Class<?> rc=cls("com.gigadevice.venustool","com.gigadevice.venustool.clockconfiginfo.RCUCondition");
   Object condition=rc.getMethod("getInstance").invoke(null);
   for(String field:new String[]{"RCUConfigControlMap","RCUClockSourceMap"}) {
    java.util.Map<?,?> controls=(java.util.Map<?,?>)rc.getField(field).get(condition);
    for(Object control:controls.values()) {
     Class<?> ct=control.getClass();
     String type=(String)ct.getMethod("getType").invoke(control);
     java.awt.Component component;
     if(type.equalsIgnoreCase("Combo")) {
      java.util.Map<?,?> enums=(java.util.Map<?,?>)ct.getMethod("getEnumValuesMap").invoke(control);
      javax.swing.JComboBox<Object> combo=new javax.swing.JComboBox<>(enums.keySet().toArray());
      combo.setSelectedItem(ct.getMethod("getDisplayText").invoke(control)); component=combo;
     } else {
      String value=(String)ct.getMethod("getControlCurrentTextValue").invoke(control);
      component=new javax.swing.JTextField(value);
     }
     ct.getMethod("setControlComponent",java.awt.Component.class).invoke(control,component);
    }
   }
   // Parse vendor DMA enum definitions before the generator translates values.
   Class<?> dma=cls("com.gigadevice.periconfigview","com.gigadevice.periconfigview.utils.DMAConfigUtil");
   dma.getMethod("DMAXMLInfoParse").invoke(null);
   Class<?> gen=cls("com.gigadevice.codegenerate","com.gigadevice.codegenerate.filegenerate.GenerateCodeAction");
   Object g=gen.getMethod("getInstance").invoke(null);
   Object result=gen.getMethod("onMenuItemGenerateCode",IProgressMonitor.class).invoke(g,new NullProgressMonitor());
   System.out.println("EB_GENERATION_RESULT="+result); ws.save(true,null);
   for(org.eclipse.core.runtime.jobs.Job job:org.eclipse.core.runtime.jobs.Job.getJobManager().find(null)) {
    if(job.getClass().getName().contains("pdom")) {job.cancel();job.join();}
   }
   return result.toString().equals("GENERATE_SUCESS")?EXIT_OK:3;
  } catch(Throwable e){e.printStackTrace();return 1;}
 }
 public void stop(){}
}

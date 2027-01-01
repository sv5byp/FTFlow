"""Configure only the disposable GitHub Mac runner's virtual display."""
import ctypes as c,json,os,sys
from pathlib import Path
assert sys.platform=='darwin' and os.environ.get('GITHUB_ACTIONS')=='true'
cg=c.CDLL('/System/Library/Frameworks/CoreGraphics.framework/CoreGraphics')
cf=c.CDLL('/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation')
cg.CGMainDisplayID.restype=c.c_uint32
cg.CGDisplayCopyAllDisplayModes.argtypes=[c.c_uint32,c.c_void_p];cg.CGDisplayCopyAllDisplayModes.restype=c.c_void_p
cf.CFArrayGetCount.argtypes=[c.c_void_p];cf.CFArrayGetCount.restype=c.c_long
cf.CFArrayGetValueAtIndex.argtypes=[c.c_void_p,c.c_long];cf.CFArrayGetValueAtIndex.restype=c.c_void_p
for name in ['CGDisplayModeGetWidth','CGDisplayModeGetHeight']:
 f=getattr(cg,name);f.argtypes=[c.c_void_p];f.restype=c.c_size_t
cg.CGDisplaySetDisplayMode.argtypes=[c.c_uint32,c.c_void_p,c.c_void_p];cg.CGDisplaySetDisplayMode.restype=c.c_int
cf.CFRelease.argtypes=[c.c_void_p]
display=cg.CGMainDisplayID();array=cg.CGDisplayCopyAllDisplayModes(display,None);modes=[];choices=[]
if array:
 for i in range(cf.CFArrayGetCount(array)):
  mode=cf.CFArrayGetValueAtIndex(array,i);w=cg.CGDisplayModeGetWidth(mode);h=cg.CGDisplayModeGetHeight(mode)
  modes.append([w,h])
  if w>=1440 and h>=900:choices.append((abs(w-1920)+abs(h-1080),w,h,mode))
 result={'available_modes':modes,'selected':None,'error':None}
 if choices:
  _,w,h,mode=sorted(choices)[0];result['error']=cg.CGDisplaySetDisplayMode(display,mode,None);result['selected']=[w,h]
 cf.CFRelease(array)
else:result={'available_modes':[],'selected':None,'error':'no virtual display modes'}
Path('probe-logs/display-configuration.json').write_text(json.dumps(result,indent=2));print('Disposable native display:',result,flush=True)

from pathlib import Path
import subprocess,sys
program=str(Path(sys.argv[1]).resolve())
try:
 subprocess.run([program],check=True,timeout=180)
except (subprocess.CalledProcessError,subprocess.TimeoutExpired):
 with Path('../probe-logs/native-io-backtrace.log').open('wb') as out:
  try:subprocess.run(['lldb','--batch','-k','thread backtrace all','-o','run','-o','thread backtrace all','-o','quit','--',program],stdout=out,stderr=subprocess.STDOUT,timeout=180)
  except Exception as e:out.write(str(e).encode())
 raise

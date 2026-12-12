import os,subprocess
from pathlib import Path
binary=os.environ.get('PS4DM_INSTALL_PROBE_TEST_BINARY',str(Path('build/host/test_install_probe').resolve()))
for mode in ('normal','app-init-fail','missing-app-symbol','bgft-init-fail','bgft-term-fail'):
 result=subprocess.run([binary,mode],capture_output=True,text=True,timeout=10)
 assert result.returncode==0,(mode,result.stdout,result.stderr)
print('install_probe: explicit invocation, symbol/init failures, idempotence and heap retention/term retry passed; no installation tasks')

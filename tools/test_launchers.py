from pathlib import Path
import tempfile,subprocess,os,types,sys,runpy
from unittest.mock import patch
root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as work:
    d=Path(work).resolve()
    (d/'dp666').mkdir()
    (d/'dp666/firmware.bin').write_bytes(b'test')
    for f in ('flash.sh','flash_mac.sh','flash_windows.py'):
        (d/f).write_bytes((root/f).read_bytes())
    for name,cmd in [('uname','echo "$OS_NAME"'),('esptool','if [ "$1" = version ]; then echo "esptool v$MAJOR.1"; else echo "$*" > trace; fi')]:
        (d/name).write_text('#!/bin/sh\n'+cmd+'\n')
        (d/name).chmod(0o755)
    for major in ('4','5'):
        reset,write=('no_reset','write_flash') if major=='4' else ('no-reset','write-flash')
        def expected(port):
            return f'--chip esp32 --port {port} --baud 921600 --before {reset} --after {reset} {write} 0x10000'
        for osname,f in [('Linux','flash.sh'),('Darwin','flash_mac.sh')]:
            env=dict(os.environ,PATH=work+':'+os.environ['PATH'],OS_NAME=osname,MAJOR=major)
            subprocess.run(['bash',f,'/dev/null'],cwd=d,env=env,check=True,capture_output=True)
            assert (d/'trace').read_text().strip()==expected('/dev/null')+' dp666/firmware.bin'
        ports=types.SimpleNamespace(comports=lambda:[types.SimpleNamespace(device='COM15',description='test')])
        with patch.dict(sys.modules,{'serial.tools.list_ports':ports}),patch('importlib.metadata.version',return_value=major),patch('builtins.input',return_value='1'),patch('subprocess.run') as run:
            run.return_value.returncode=0
            runpy.run_path(str(d/'flash_windows.py'),run_name='__main__')
            assert run.call_args.args[0]==[sys.executable,'-m','esptool',*expected('COM15').split(),str(d/'dp666/firmware.bin')]
print('All launcher simulations passed')

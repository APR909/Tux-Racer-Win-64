"""Run the headless decoder with a bounded timeout and useful CI diagnostics."""
import subprocess
import sys
try:
    result = subprocess.run(['./bunny_runtime_test'], cwd='engine/build/native',
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            text=True, timeout=90)
    output, code = result.stdout, result.returncode
except subprocess.TimeoutExpired as exc:
    output = exc.stdout or b''
    if isinstance(output, bytes):
        output = output.decode('utf-8', 'replace')
    code = 124
print(output, end='')
if code:
    last = ' '.join(output.splitlines()[-8:])
    print(f'::error::Native decoder exit {code}: {last}')
sys.exit(code)

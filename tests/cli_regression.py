import pathlib
import subprocess
import sys
import tempfile

exe = sys.argv[1]

def run(*args):
    return subprocess.run([exe, *map(str, args)], capture_output=True, text=True, timeout=15)

with tempfile.TemporaryDirectory() as temp:
    root = pathlib.Path(temp)
    blacklist = root / 'blacklist.txt'
    for ending in (b'\n', b'\r\n'):
        blacklist.write_bytes(b'7' + ending)
        result = run('--preset', 'pin', '--length', '1', '--custom-chars', '7', '--blacklist-file', blacklist, '--quiet')
        assert result.returncode != 0 and not result.stdout
    result = run('--blacklist', 'password', '--quiet')
    assert result.returncode == 2 and 'blacklist' in result.stderr.lower()
    result = run('--seed', '42', '--advanced', '--no-color')
    assert result.returncode == 0 and 'predictable' in result.stderr
    assert 'Security Rating:' not in result.stdout and 'Expected crack time:' not in result.stdout
    result = run('--seed', '42', '--quiet')
    assert result.returncode == 0 and len(result.stdout.splitlines()) == 1 and 'predictable' in result.stderr
    output = root / 'passwords'
    result = run('--save-only', '--save-file', output)
    assert result.returncode == 0 and not result.stdout and output.read_text().strip()
    result = run('--save-only', '--save-file', output)
    assert result.returncode != 0 and not result.stdout
    assert run('--save-only').returncode == 2
    assert run('--length', '4097').returncode == 2
    assert run('--num-passwords', '100001').returncode == 2
    result = run('--fake-credentials', '--count', '100', '--seed', '42', '--save-only', '--save-file', root / 'credentials')
    assert result.returncode == 0 and not result.stdout

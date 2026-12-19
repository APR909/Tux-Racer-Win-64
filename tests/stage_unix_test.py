"""Exercise both launchers, including a package path with spaces."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
script = root / 'engine/scripts/stage-unix.sh'
with tempfile.TemporaryDirectory(prefix='tux racer ') as tmp:
    base = Path(tmp)
    data = base / 'game data'
    data.mkdir()
    (data / 'tuxracer_init.tcl').write_text('# dummy data\n')
    game = base / 'game'
    game.write_text('#!/bin/sh\nprintf "%s\\n%s\\n" "$PWD" "$1" > "$TEST_OUTPUT"\n')
    game.chmod(0o755)
    for platform in ('linux', 'macos'):
        dest = base / (platform + ' package')
        cmd = ['bash', str(script), platform, str(game), str(data), str(dest)]
        print('Staging', platform, flush=True)
        subprocess.run(cmd, check=True, timeout=30)
        app = dest / 'Tux Racer Revamp.app/Contents'
        launcher = dest / 'Play-TuxRacer' if platform == 'linux' else app / 'MacOS/TuxRacer'
        expected = dest if platform == 'linux' else app / 'Resources'
        assert (expected / 'data/tuxracer_init.tcl').is_file()
        if platform == 'macos':
            assert (app / 'Info.plist').is_file()
        output = base / (platform + '.txt')
        env = dict(os.environ, TEST_OUTPUT=str(output))
        print('Launching', platform, flush=True)
        subprocess.run([str(launcher), 'argument with spaces'], cwd='/', env=env, check=True, timeout=30)
        assert output.read_text().splitlines() == [str(expected.resolve()), 'argument with spaces']
        assert subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=30).returncode != 0
print('Linux and macOS staging and launcher checks passed')

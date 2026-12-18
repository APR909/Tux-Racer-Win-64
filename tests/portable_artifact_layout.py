"""Guard against uploading a ZIP inside GitHub's already-zipped artifact."""
from pathlib import Path
workflow = (Path(__file__).resolve().parents[1] / '.github/workflows/windows-source-build.yml').read_text()
section = workflow.split('      - name: Upload portable game\n', 1)[1].split('      - name:', 1)[0]
assert 'name: TuxRacerWin-Revamp-portable' in section
assert 'path: engine/build/windows-msys2/package/' in section
assert '.zip' not in section.lower() and 'compression-level: 0' not in section
assert 'Package contains a nested compressed archive' in workflow
print('Portable artifact uploads the game directory, without a nested ZIP')

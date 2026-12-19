"""Check synthetic detail is deterministic, bounded and absent above the horizon."""
import importlib.util
from pathlib import Path
import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('regional_skies', root / 'scripts/build-regional-skies.py')
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
for name in ('forest', 'glacier'):
    source = Image.open(root / 'artwork' / f'{name}_panorama.png')
    before = np.asarray(source.convert('RGB').resize((512, 256), Image.Resampling.LANCZOS), dtype=np.int16)
    first = module.landscape_detail(source, name, width=512)
    second = module.landscape_detail(source, name, width=512)
    assert np.array_equal(first, second), name + ': non-deterministic'
    delta = np.abs(first.astype(np.int16) - before)
    assert delta[:125].max() == 0, name + ': changed the sky'
    assert delta[160:].mean() > .5, name + ': no added detail'
    assert delta.max() < 70, name + ': excessive change'
print('Regional sky detail is deterministic, bounded, and masked from the sky')

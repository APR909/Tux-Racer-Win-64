"""Generate optional visual and sound effects (Pillow and NumPy required)."""
from pathlib import Path
import math
import wave
import numpy as np
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
# The existing fish faces left. A small transparent wedge at the snout is the
# open-mouth frame, leaving all body pixels and the original sprite untouched.
fish = Image.open(ROOT/'data/courses/common/herring_standard.rgb').convert('RGBA')
assert fish.size == (256, 256)
alpha = fish.getchannel('A')
draw = ImageDraw.Draw(alpha)
draw.polygon([(0, 124), (0, 136), (19, 130)], fill=0)
fish.putalpha(alpha)
fish.save(ROOT/'data/remaster/herring_open.rgb', format='SGI', compression='raw')

# Soft transparent cloud puffs, no imported art or random game state.
rng = np.random.default_rng(419)
y,x = np.mgrid[0:256,0:256]
cloud = np.zeros((256,256), dtype=np.float64)
for k in range(30):
    cx = rng.uniform(32,224); cy = 128 + rng.normal(0,21)
    sx = rng.uniform(20,45); sy = rng.uniform(10,27)
    cloud += rng.uniform(.08,.22)*np.exp(-((x-cx)**2/(2*sx*sx)+(y-cy)**2/(2*sy*sy)))
edge = np.clip((np.minimum(x,255-x)/28),0,1)*np.clip((np.minimum(y,255-y)/28),0,1)
a = np.uint8(np.clip(cloud*edge*.65,0,.68)*255)
rgba = np.empty((256,256,4), dtype=np.uint8)
rgba[:,:,:3] = (244,248,255); rgba[:,:,3] = a
Image.fromarray(rgba,'RGBA').save(ROOT/'data/remaster/cloud_puff.rgb',format='SGI',compression='raw')

# Short three-note ascending chime, blended and faded (not an original asset).
rate=44100
length=.68
t=np.arange(round(length*rate))/rate
sound=np.zeros_like(t)
for start,freq in ((0.0,660.0),(.13,830.61),(.26,987.77)):
    local=np.maximum(t-start,0)
    env=np.where(t>=start, np.minimum(local/.012,1)*np.exp(-local*6.5),0)
    sound += .28*env*(np.sin(2*math.pi*freq*local)+.22*np.sin(4*math.pi*freq*local))
sound *= np.minimum(1,np.maximum(0,(length-t)/.06))
sound=np.clip(sound,-.85,.85)
pcm=np.asarray(sound*32767,dtype='<i2')
with wave.open(str(ROOT/'data/sounds/fish_goal.wav'),'wb') as f:
    f.setnchannels(1); f.setsampwidth(2); f.setframerate(rate); f.writeframes(pcm.tobytes())

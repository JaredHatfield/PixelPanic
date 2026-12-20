"""Drive mGBA via libretro, recording real video output."""
import ctypes as c
import os
from pathlib import Path
from PIL import Image, ImageChops

core = c.CDLL(os.getenv('MGBA_CORE', '.tools/mgba_libretro.dylib'))
callbacks = []
def bind(name, result, args, fn):
    callback = c.CFUNCTYPE(result, *args)(fn)
    callbacks.append(callback)
    getattr(core, 'retro_set_' + name)(callback)

ptr, uint, size = c.c_void_p, c.c_uint, c.c_size_t
def env(cmd, data):
    if cmd == 10:
        assert c.c_int.from_address(data).value == 2
        return True
    return False

def video(data, w, h, pitch):
    global screen
    if data:
        screen = Image.frombytes('RGB', (w,h), c.string_at(data, pitch*h), 'raw','BGR;16',pitch)

bind('environment',c.c_bool,[uint,ptr],env)
bind('video_refresh',None,[ptr,uint,uint,size],video)
bind('audio_sample',None,[c.c_short]*2,lambda *_: None)
audio = set()
def samples(data, count):
    if len(audio)<100:
        audio.update((c.c_short*(count*2)).from_address(data))
    return count
bind('audio_sample_batch',size,[ptr,size],samples)
bind('input_poll',None,[],lambda: None)
bind('input_state',c.c_short,[uint]*4,lambda port,dev,index,key: int(key in held))
core.retro_init()
rom = Path(os.getenv('TEST_ROM', 'rom/PixelPanic.gba')).read_bytes()
if os.getenv('PANEL_VERSION'):
    assert ('PixelPanic ' + os.environ['PANEL_VERSION']).encode() + b'\0' in rom
assert (sum(rom[160:190])+25)%256 == 0
info = (ptr*4)(None,c.cast(c.c_char_p(rom),ptr),len(rom),None)
core.retro_load_game.restype = c.c_bool
assert core.retro_load_game(info)

def run(key=-1,n=5):
    global held
    held = key if isinstance(key, tuple) else (key,)
    for _ in range(n):
        core.retro_run()

def tap(key):
    run(key)
    run()

def capture(name):
    screen.save(f'screenshots/native/{name}.png')


core.retro_get_memory_data.restype = ptr
def memory():
    return c.string_at(core.retro_get_memory_data(0),8192)
run(n=75)
capture('01_title')
tap(2)
capture('guide')
tap(0)
tap(8)
tap(7)
capture('02_picker')
tap(8)
capture('ready')
# Measure the moving playfield, excluding HUD changes, through three
# corners, a completed capture and continued scrolling.
previous=None
duplicates=[]
for j in range(224):
    run([7,5,6,4][min(j//48,3)],1)
    pixels=screen.crop((0,24,240,160)).tobytes()
    if pixels==previous:
        duplicates.append(j)
    previous=pixels
    if j==95:
        capture('03_gameplay_midgame')
print(f"Repeated gameplay frames: {duplicates}")
assert len(duplicates)<=2
capture('claim')
print(memory()[:9],len(audio))
tap(3)
capture('pause')
assert len(audio)>10
saved=memory()[:9]
assert saved[0]==0xa7 and int.from_bytes(saved[1:5],'little')>0
paused=screen.tobytes()
run(n=50)
assert screen.tobytes()==paused
tap(3)
run(n=265)
capture('respawn')
# The first wall collision must allow play to continue. Let the field race
# until a winner freezes the final frame.
countdown=screen.tobytes()
run(n=150)
assert screen.tobytes()!=countdown
last=None
for i in range(600):
    run(n=30)
    if last==screen.tobytes():
        break
    last=screen.tobytes()
else:
    raise AssertionError('No match winner after 18000 frames')
capture('result')
saved=memory()[:9]
frozen=screen.copy()
run(n=60)
assert screen.tobytes()==frozen.tobytes()
tap(2)
bounds=ImageChops.difference(screen,frozen).getbbox()
assert bounds and bounds[2]-bounds[0]<=144 and bounds[3]-bounds[1]<=16
tap(2)
assert screen.tobytes()==frozen.tobytes()
tap(8)
assert screen.crop((0,24,240,160)).tobytes()==Image.open('screenshots/native/ready.png').crop((0,24,240,160)).tobytes()
core.retro_reset()
run(n=75)
assert memory()[:9]==saved
def digits(image,x,y,width):
    return bytes(r>220 and g>220 and b>220 for r,g,b in image.crop((x,y,x+width,y+7)).get_flattened_data())
width=8*len(str(int.from_bytes(saved[1:5],"little")))
assert digits(screen,168-width,133,width)==digits(frozen,176-width,0,width)
core.retro_unload_game()
core.retro_deinit()

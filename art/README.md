# The pictures
The hall as a Blender scene, written in Python (`pip install bpy opencv-python OpenEXR shapely`). It takes a few hours on a small computer.
```
mkdir plug
for v in w c; do python3 plug.py $v f parts; python3 plug.py $v f plate; done; python3 plug.py w f slices; python3 plug.py w f patch
python3 pack.py plug ../Source/assets/hall.pack
```
`w` is the hall, `c` the bench of one slice. `t` instead of `f` renders small, quick tests.

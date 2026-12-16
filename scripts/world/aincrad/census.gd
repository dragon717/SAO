extends Resource
## Godot X, terrain Y, Godot Z, height, bearing, species, width ratio, tint.
## Every cell is a contiguous slice. A position is never regenerated on the headset.
@export var roots:=PackedFloat32Array()
@export var cells:Dictionary={}
@export var cell_width:=128.
@export var count:=0


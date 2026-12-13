extends "res://scripts/world/landscape.gd"
## Small destinations share inventory, elemental state, ray activation and
## time travel. Their atmosphere and steering hooks are local to the region.
func embark(_game) -> void: pass
func depart(_game) -> void: pass
func step(_game,_dt:float) -> void: pass
func controls_motion() -> bool: return false
func action(_game) -> bool: return false
func auxiliary(_game) -> void: pass
func prompt(_game) -> String: return ""
func capture_region() -> Dictionary: return {}
func restore_region(_data:Dictionary) -> void: pass
func floor_level(_at:Vector3) -> float: return 0.
func splash(_at:Vector3,_strength:float) -> void: pass
func handle_key(_key:int,_game) -> bool: return false
func player_start() -> Vector3: return Vector3(0.,.1,0.)

func set_cell(cell:Vector2i,value:Color) -> void:
	fires.erase(cell)
	image.set_pixelv(cell,value)
	dirty=true

func restore_snapshot(pixels:PackedByteArray,state:Dictionary) -> void:
	image=Image.create_from_data(SIZE,SIZE,false,Image.FORMAT_RGBA8,pixels)
	fires=state.duplicate()
	dirty=true
	refresh_texture()

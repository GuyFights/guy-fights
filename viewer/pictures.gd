## The fight's pictures, loaded in the background so that no frame waits for one, and let go when no fight needs them.
## "Assets/Guys/.." in the game's data is "res://assets/Guys/.." here; a mod's pictures are ordinary files.
extends RefCounted

var _ready_textures := {}   # file name in the data -> Texture2D or null (missing)
var _waiting := {}          # file name -> resource path asked for
var total := 0              # pictures asked for by the current fight, for the progress bar

static func resource_path(file: String) -> String:
	return "res://assets/" + file.trim_prefix("Assets/")

## Every picture in the folders of the Guys that the given files belong to (their poses, equipment, projectiles and effects).
static func folders_of(files: PackedStringArray) -> PackedStringArray:
	var folders := {}
	for file in files:
		var parts := file.split("/")
		if parts.size() > 3 and parts[0] == "Assets" and parts[1] == "Guys":
			folders["Assets/Guys/" + parts[2]] = true
	var out := PackedStringArray()
	var open: Array = folders.keys()
	while not open.is_empty():
		var folder: String = open.pop_back()
		for entry in ResourceLoader.list_directory(resource_path(folder)):
			if entry.ends_with("/"):
				open.append(folder + "/" + entry.trim_suffix("/"))
			elif entry.get_extension() in ["png", "svg"]:
				out.append(folder + "/" + entry)
	return out

## Starts a new fight: asks for its pictures and drops every picture it does not use.
func begin(files: PackedStringArray) -> void:
	var wanted := {}
	for file in files:
		wanted[file] = true
	for file in _ready_textures.keys():
		if not wanted.has(file):
			_ready_textures.erase(file)
	total = wanted.size()
	for file in wanted:
		request(file)

func request(file: String) -> void:
	if file.is_empty() or _ready_textures.has(file) or _waiting.has(file):
		return
	if file.is_absolute_path() and not file.begins_with("res://"):
		var image := Image.load_from_file(file) if FileAccess.file_exists(file) else null
		_ready_textures[file] = ImageTexture.create_from_image(image) if image != null else null
		return
	var path := file if file.begins_with("res://") else resource_path(file)
	if not ResourceLoader.exists(path) or ResourceLoader.load_threaded_request(path, "Texture2D") != OK:
		_ready_textures[file] = null
		return
	_waiting[file] = path

## Takes over the pictures that have arrived. Returns how many are still on the way.
func poll() -> int:
	for file in _waiting.keys():
		var status := ResourceLoader.load_threaded_get_status(_waiting[file])
		if status == ResourceLoader.THREAD_LOAD_IN_PROGRESS:
			continue
		_ready_textures[file] = ResourceLoader.load_threaded_get(_waiting[file]) if status == ResourceLoader.THREAD_LOAD_LOADED else null
		_waiting.erase(file)
	return _waiting.size()

## The picture, or null while it is on the way or if it is missing. A picture not asked for yet is asked for now.
func texture(file: String) -> Texture2D:
	if not _ready_textures.has(file):
		request(file)
		# a file of the player's own is read at once
		return _ready_textures.get(file)
	return _ready_textures[file]

## A file that was written anew is read again.
func forget(file: String) -> void:
	_ready_textures.erase(file)

func loaded_count() -> int:
	return _ready_textures.size()

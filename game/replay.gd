extends RefCounted

const EXAMPLE = "res://training/exchange.misura"
const MAX_BYTES = 32 * 1024 * 1024
const MAX_TICKS = 30 * 60 * 240
const DAMAGED = "Replay is incomplete or damaged."
const WRITE_FAILED = "Could not save. Check available disk space."

var path = "user://last-match-v12.misura"
var worker: Thread

func has_save() -> bool:
	return FileAccess.file_exists(path)

# The footer protects both the command stream and the original player's side.
# Keep the raw header first so the existing capture tool can still read it.
func save(core, slot: int, duration: int) -> String:
	if duration < 1:
		return "Play a moment before saving."
	if duration > MAX_TICKS:
		return "Replays can be up to 30 minutes long."
	var trace: String = core.call("run", "T")
	var payload := trace + "END %d " % slot
	var data := payload + payload.sha256_text() + "\n"
	if data.length() > MAX_BYTES:
		return "This replay exceeds the 32 MB limit."
	var dest := ProjectSettings.globalize_path(path)
	var temp := dest + ".tmp"
	var file := FileAccess.open(temp, FileAccess.WRITE)
	if not file:
		return WRITE_FAILED
	file.store_string(data)
	file.flush()
	var valid := file.get_error() == OK and file.get_position() == data.length()
	file.close()
	if not valid or DirAccess.rename_absolute(temp, dest) != OK:
		DirAccess.remove_absolute(temp)
		return WRITE_FAILED
	return ""

func begin(example: bool) -> bool:
	if worker != null:
		return false
	var core = ClassDB.instantiate("MisuraCore")
	worker = Thread.new()
	if worker.start(rebuild.bind(core, EXAMPLE if example else path, example)) != OK:
		worker = null
		return false
	return true

func finish() -> Dictionary:
	var result = worker.wait_to_finish()
	worker = null
	return result if result is Dictionary else {"error": DAMAGED}

# The worker owns a separate native session and never touches the scene tree.
func rebuild(core, source: String, example: bool) -> Dictionary:
	var file := FileAccess.open(source, FileAccess.READ)
	if not file:
		return {"error": "Could not open the replay."}
	var size := file.get_length()
	if size < 1 or size > MAX_BYTES:
		return {"error": DAMAGED}
	var trace := file.get_as_text()
	file.close()
	if trace.length() != size:
		return {"error": DAMAGED}
	var slot := 0
	if not example:
		var footer := trace.rfind("\nEND ")
		if footer < 0 or not trace.ends_with("\n"):
			return {"error": DAMAGED}
		var fields := trace.substr(footer + 1).trim_suffix("\n").split(" ")
		if fields.size() != 3 or fields[1] not in ["0", "1"] or fields[2].length() != 64:
			return {"error": DAMAGED}
		if trace.left(-65).sha256_text() != fields[2]:
			return {"error": DAMAGED}
		slot = int(fields[1])
		trace = trace.left(footer + 1)
	var meta = JSON.parse_string(core.call("run", "L" + trace))
	if not meta is Dictionary or meta.has("error"):
		if meta is Dictionary and meta.get("error") == "version":
			return {"error": "Replay requires a different game version."}
		return {"error": DAMAGED}
	meta.slot = slot
	meta.example = example
	meta.core = core
	return meta

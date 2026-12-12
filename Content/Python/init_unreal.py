"""Direct .uproject launch gets the same first-run preparation as the Windows launcher."""
import traceback
import unreal

def _open_relay(delta_seconds):
    global _relay_ticks
    _relay_ticks += delta_seconds
    if _relay_ticks < 1.0:
        return
    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    if not editor or not editor.get_editor_world():
        return
    unreal.unregister_slate_post_tick_callback(_relay_handle)
    try:
        import bake_relay
        if not bake_relay.disk_complete():
            bake_relay.build()
        elif editor.get_editor_world().get_name() == "NightDispatch":
            bake_relay.preview()
    except Exception:
        unreal.log_error("Rainline first launch failed.\n" + traceback.format_exc())
        unreal.EditorDialog.show_message("Rainline setup", "Content preparation stopped. See the Output Log for the source file or package involved. Close the editor and run Play_Rainline.bat to retry.", unreal.AppMsgType.OK)

_relay_ticks = 0.0
_cmd = unreal.SystemLibrary.get_command_line().lower()
if unreal.is_editor() and not any(s in _cmd for s in ("-rainlinebake", "-game", "-run=", "-executepythonscript", "-unattended")):
    _relay_handle = unreal.register_slate_post_tick_callback(_open_relay)

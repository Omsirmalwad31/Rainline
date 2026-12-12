"""Create the project's UE-native assets from the bundled sound and texture masters.
Runs inside the full Unreal Editor. Resume-safe after an interrupted first launch.
"""
from pathlib import Path
import os
import unreal as ue

ROOT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
ART = ROOT / "SourceArt"
BASE = "/Game/Relay"
MAP = BASE + "/Maps/NightDispatch"
STAMP = ROOT / "Saved" / "RainlineContent-UE58-v1.ready"
SOUNDS = ("RoofStep", "MetalStep", "GuardStep", "Splash", "Wall", "Grip", "Slide", "Land",
          "Impact", "Push", "Relay", "Caught", "Finish", "Rain", "City", "Thunder")
FAMILIES = {"Roof": 400, "Concrete": 450, "Metal": 165, "Window": 5400,
            "Wood": 320, "Paint": 170}
M = ue.MaterialEditingLibrary
ASSETS = ue.EditorAssetLibrary

def save(obj):
    if not ASSETS.save_loaded_asset(obj, False):
        raise RuntimeError("Could not save " + obj.get_path_name())

def master_paths():
    for family in FAMILIES:
        yield ART / "Textures" / ("T_" + family + ".png"), BASE + "/Textures"
        if family != "Window":
            yield ART / "Textures" / ("N_" + family + ".png"), BASE + "/Textures"
    for name in ("SM_AirHandler", "SM_HeaderTank", "SM_MicrowaveDish"):
        yield ART / "Meshes" / (name + ".fbx"), BASE + "/Meshes"
    for name in SOUNDS:
        yield ART / "Audio" / (name + ".wav"), BASE + "/Audio"

def disk_complete():
    if not STAMP.is_file():
        return False
    native = ROOT / "Content" / "Relay"
    return ((native / "Maps/GridBlackout.umap").is_file() and (native / "Maps/NightDispatch.umap").is_file() and
            all((native / folder.rsplit("/", 1)[-1] / (source.stem + ".uasset")).is_file()
                for source, folder in master_paths()) and
            all((native / "Materials" / ("M_" + f + ".uasset")).is_file()
                for f in list(FAMILIES) + ["Figure"]))

def import_masters():
    tasks = []
    for src, dest in master_paths():
        if not src.is_file():
            raise FileNotFoundError(src)
        if ASSETS.does_asset_exist(dest + "/" + src.stem):
            continue
        task = ue.AssetImportTask()
        task.set_editor_property("filename", str(src))
        task.set_editor_property("destination_path", dest)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        if src.suffix == ".fbx":
            options = ue.FbxImportUI()
            options.set_editor_property("automated_import_should_detect_type", False)
            options.set_editor_property("mesh_type_to_import", ue.FBXImportType.FBXIT_STATIC_MESH)
            options.set_editor_property("import_as_skeletal", False)
            options.set_editor_property("import_mesh", True)
            options.set_editor_property("import_materials", False)
            options.set_editor_property("import_textures", False)
            data = options.get_editor_property("static_mesh_import_data")
            data.set_editor_property("combine_meshes", True)
            data.set_editor_property("auto_generate_collision", False)
            data.set_editor_property("build_nanite", True)
            task.set_editor_property("factory", ue.FbxFactory())
            task.set_editor_property("options", options)
        tasks.append(task)
    if tasks:
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for src, dest in master_paths():
        asset = ASSETS.load_asset(dest + "/" + src.stem)
        if not asset:
            raise RuntimeError("Import failed for " + src.name)
        if src.stem.startswith("N_"):
            asset.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_NORMALMAP)
            asset.set_editor_property("srgb", False)
            save(asset)
        elif src.stem in ("Rain", "City"):
            asset.set_editor_property("looping", True)
            save(asset)

def material(name):
    path = BASE + "/Materials/M_" + name
    if ASSETS.does_asset_exist(path):
        mat = ASSETS.load_asset(path)
        M.delete_all_material_expressions(mat)
    else:
        mat = ue.AssetToolsHelpers.get_asset_tools().create_asset("M_" + name, BASE + "/Materials",
                                                                   ue.Material, ue.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Cannot create " + path)
    return mat

def pin(source, dest, inputs, out=""):
    for name in inputs:
        if M.connect_material_expressions(source, out, dest, name):
            return
    raise RuntimeError("Missing pin on " + dest.get_name() + " for " + str(inputs))

def output(source, prop, pin_name=""):
    if not M.connect_material_property(source, pin_name, prop):
        raise RuntimeError("Could not connect material property " + str(prop))

def build_material(family, tile):
    mat = material(family)
    def node(cls, x, y):
        return M.create_material_expression(mat, cls, x, y)
    def scalar(name, default, x, y):
        expr = node(ue.MaterialExpressionScalarParameter, x, y)
        expr.set_editor_property("parameter_name", name)
        expr.set_editor_property("default_value", default)
        return expr
    def pair(cls, a, b, x, y):
        n = node(cls, x, y)
        pin(a, n, ["A"]); pin(b, n, ["B"])
        return n
    def lerp(a, b, alpha, x, y):
        n = pair(ue.MaterialExpressionLinearInterpolate, a, b, x, y)
        pin(alpha, n, ["Alpha"]); return n

    world = node(ue.MaterialExpressionWorldPosition, -1150, -180)
    proj = node(ue.MaterialExpressionCustom, -910, -160)
    in_pos = ue.CustomInput()
    in_pos.set_editor_property("input_name", "P")
    proj.set_editor_property("inputs", [in_pos])
    proj.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT2)
    proj.set_editor_property("description", "World planar projection")
    proj.set_editor_property("code",
        "float3 n=abs(cross(ddx(P),ddy(P))); "
        "float2 uv=n.z>=max(n.x,n.y)?P.xy:(n.x>n.y?float2(P.y,-P.z):float2(P.x,-P.z)); "
        + ("return uv/float2(%.1f,%.1f);" % (tile,tile*1.30) if family == "Window"
           else "return uv/%.1f;" % tile))
    pin(world, proj, ["P"])
    def sample(prefix, y):
        t = node(ue.MaterialExpressionTextureSample, -610, y)
        tex = ASSETS.load_asset(BASE + "/Textures/" + prefix + "_" + family)
        t.set_editor_property("texture", tex)
        t.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_NORMAL
                              if prefix == "N" else ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
        pin(proj, t, ["UVs", "Coordinates", ""])
        return t
    tex = sample("T", -230)
    tint = node(ue.MaterialExpressionVectorParameter, -600, 40)
    tint.set_editor_property("parameter_name", "Color")
    tint.set_editor_property("default_value", ue.LinearColor(1, 1, 1, 1))
    base = pair(ue.MaterialExpressionMultiply, tex, tint, -320, -175)
    wet = scalar("Wet", 0, -610, 390)
    dark = scalar("WetAlbedo", 0.69, -610, 530)
    one = scalar("DryAlbedo", 1.0, -610, 650)
    absorb = lerp(one, dark, wet, -320, 330)
    base_wet = pair(ue.MaterialExpressionMultiply, base, absorb, -35, -160)
    output(base_wet, ue.MaterialProperty.MP_BASE_COLOR)
    glow = scalar("Glow", 0, -325, 82)
    output(pair(ue.MaterialExpressionMultiply, base, glow, -35, 0), ue.MaterialProperty.MP_EMISSIVE_COLOR)
    rough = scalar("Rough", 0.75, -380, 630)
    soaked = scalar("WetRoughness", 0.16 if family != "Concrete" else .30, -380, 775)
    output(lerp(rough, soaked, wet, -40, 390), ue.MaterialProperty.MP_ROUGHNESS)
    output(scalar("Metallic", 0.08, -52, 650), ue.MaterialProperty.MP_METALLIC)
    if family != "Window":
        output(sample("N", -480), ue.MaterialProperty.MP_NORMAL)
    M.set_material_usage(mat, ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    M.set_material_usage(mat, ue.MaterialUsage.MATUSAGE_NANITE)
    M.recompile_material(mat)
    save(mat)

def figure_material():
    mat = material("Figure")
    color = M.create_material_expression(mat, ue.MaterialExpressionVertexColor, -340, -30)
    output(color, ue.MaterialProperty.MP_BASE_COLOR)
    rough = M.create_material_expression(mat, ue.MaterialExpressionConstant, -320, 145)
    rough.set_editor_property("r", .66)
    output(rough, ue.MaterialProperty.MP_ROUGHNESS)
    mat.set_editor_property("two_sided", True)
    M.recompile_material(mat)
    save(mat)

def preview():
    actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
    district = next((a for a in actors.get_all_level_actors() if isinstance(a, ue.RelayDistrict)), None)
    if district:
        district.rebuild()

def make_level(map_path, breakers=()):
    levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    editor = ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
    actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
    if ASSETS.does_asset_exist(map_path):
        if not levels.load_level(map_path):
            raise RuntimeError("Could not load the chase level")
    elif not levels.new_level(map_path):
        raise RuntimeError("Could not create the chase level")
    current = list(actors.get_all_level_actors())
    city = next((a for a in current if isinstance(a, ue.RelayDistrict)), None)
    if not city:
        city = actors.spawn_actor_from_class(ue.RelayDistrict, ue.Vector(0, 0, 0))
        city.set_actor_label("Rainline - rooftop district")
    if not any(isinstance(a, ue.PlayerStart) for a in current):
        actors.spawn_actor_from_class(ue.PlayerStart, ue.Vector(170, 0, 4694))
    if breakers and not any(isinstance(a, ue.RelayTerminal) for a in current):
        for index, location in enumerate(breakers, 1):
            terminal = actors.spawn_actor_from_class(ue.RelayTerminal, ue.Vector(*location))
            if not terminal:
                raise RuntimeError("Could not place breaker " + str(index))
            terminal.set_actor_label("Breaker " + str(index))
    city.rebuild()
    collision_error = city.check_collision_layout()
    if collision_error:
        ue.log_warning("Rainline editor collision check: " + collision_error)
    else:
        ue.log("Rainline: 54 in-engine floor and headroom probes passed.")
    actors.set_selected_level_actors([])
    editor.set_level_viewport_camera_info(ue.Vector(-1140, -720, 5250), ue.Rotator(roll=0, pitch=-12, yaw=17))
    if not levels.save_current_level():
        raise RuntimeError("Could not save level: " + map_path)

def set_startup():
    ini = ROOT / "Config/DefaultEngine.ini"
    previous = ini.read_text(encoding="utf-8-sig")
    updated = previous
    for key in ("GameDefaultMap", "EditorStartupMap"):
        updated = updated.replace(key+"=/Engine/Maps/Entry", key+"="+MAP+"."+MAP.rsplit("/",1)[1])
    if updated != previous:
        temp = ini.with_suffix(".rainline.tmp")
        temp.write_text(updated, encoding="utf-8")
        os.replace(temp, ini)

def build():
    for folder in ("Textures", "Audio", "Meshes", "Materials", "Maps"):
        ASSETS.make_directory(BASE + "/" + folder)
    import_masters()
    for family, tile in FAMILIES.items():
        build_material(family, tile)
    figure_material()
    make_level(BASE + "/Maps/GridBlackout", ((1050, -650, 4600), (9950, 800, 4600), (28600, -490, 4600)))
    make_level(MAP)
    set_startup()
    STAMP.parent.mkdir(parents=True, exist_ok=True)
    STAMP.write_text("Rainline content prepared by Unreal Editor.\n", encoding="utf-8")
    if not disk_complete():
        STAMP.unlink(missing_ok=True)
        raise RuntimeError("The editor did not write every required package")
    ue.log("Rainline: NightDispatch is ready.")

if __name__ == "__main__" or "-rainlinebake" in ue.SystemLibrary.get_command_line().lower():
    build()

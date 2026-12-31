"""Run inside the CSS Unreal Editor: imports Hyperstorage's models, lights and icons from assets/, where scripts/make-models.py
puts them with their sizes, collision boxes and light colours (models.json).
"""
import json
from pathlib import Path

import unreal

assets = Path(__file__).resolve().parents[1] / "assets"
built = json.loads((assets / "models.json").read_text())
tools = unreal.AssetToolsHelpers.get_asset_tools()
L = unreal.MaterialEditingLibrary


def save(asset):
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, False):
        raise RuntimeError("Could not save " + asset.get_name())
    return asset


def vanilla(path):
    asset = unreal.EditorAssetLibrary.load_asset("/Game/FactoryGame/" + path)
    if asset is None:
        raise RuntimeError("Missing game asset: " + path)
    return asset


def import_file(path, folder, options=None):
    task = unreal.AssetImportTask()
    task.filename, task.destination_path = str(assets / path), "/Hyperstorage/" + folder
    task.automated = task.replace_existing = True
    if options:
        task.options, task.factory = options, unreal.FbxFactory()
    tools.import_asset_tasks([task])
    asset = unreal.EditorAssetLibrary.load_asset("/Hyperstorage/%s/%s" % (folder, Path(path).stem))
    if asset is None:
        raise RuntimeError("Import failed: " + path)
    return asset


# The lights: the game's Dimensional Depot material with flat textures and a colour of ours.
light_parent = vanilla("Buildable/Factory/CentralStorage/Material/MI_CentralStorage_01")


def light(name, colour):
    """Every inherited parameter is set on the instance itself: the build gun's materialise effect copies only an
    instance's own (as Hyperbelt's make-assets.py)."""
    material = tools.create_asset("MI_HyperstorageLight" + name, "/Hyperstorage/Models", unreal.MaterialInstanceConstant,
                                  unreal.MaterialInstanceConstantFactoryNew())
    if material is None:
        raise RuntimeError("Could not create the light " + name)
    L.set_material_instance_parent(material, light_parent)
    for kind in ("texture", "scalar", "vector"):
        get = getattr(L, "get_material_instance_%s_parameter_value" % kind)
        put = getattr(L, "set_material_instance_%s_parameter_value" % kind)
        for parameter in getattr(L, "get_%s_parameter_names" % kind)(light_parent):
            put(material, parameter, get(material, parameter))
    for parameter, kind, compression in (("Albedo", "BC", None), ("ReflectionMap", "Refl", unreal.TextureCompressionSettings.TC_MASKS),
                                         ("AOMasks", "AOMasks", unreal.TextureCompressionSettings.TC_MASKS),
                                         ("Normal", "N", unreal.TextureCompressionSettings.TC_NORMALMAP)):
        texture = import_file("T_HyperstorageLight%s_%s.png" % (name, kind), "Models")
        if compression:
            texture.set_editor_property("srgb", False)
            texture.set_editor_property("compression_settings", compression)
        L.set_material_instance_texture_parameter_value(material, parameter, save(texture))
        if L.get_material_instance_texture_parameter_value(material, parameter) != texture:
            raise RuntimeError("The light %s did not take its %s" % (name, parameter))
    glow = unreal.LinearColor(*[(channel / 255) ** 2.2 for channel in colour], 1.0)  # at or below 1: brighter washes out
    L.set_material_instance_vector_parameter_value(material, "Emissive Color", glow)
    if name == "Fluid":  # 3 in the game's material, which washes a fluid's colour out to pink or white
        L.set_material_instance_scalar_parameter_value(material, "Emissive Strenght", 1.0)
        if L.get_material_instance_scalar_parameter_value(material, "Emissive Strenght") != 1:
            raise RuntimeError("The fluid's light did not take its strength")
    kept = L.get_material_instance_vector_parameter_value(material, "Emissive Color")
    if max(abs(kept.r - glow.r), abs(kept.g - glow.g), abs(kept.b - glow.b)) > .01:
        raise RuntimeError("The light %s did not take its colour" % name)
    L.update_material_instance(material)
    return save(material)


lights = {name: light(name, colour) for name, colour in built["lights"].items()}
slots = {"factory": vanilla("-Shared/Material/MI_Factory_Base_01"),
         "decal": vanilla("Buildable/-Shared/Material/DecalColor_Masked"), "panel": vanilla("Buildable/-Shared/Material/Decal_Normal")}

options = unreal.FbxImportUI()
options.import_mesh = True
options.import_as_skeletal = options.import_materials = options.import_textures = False
options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
options.static_mesh_import_data.combine_meshes = True
options.static_mesh_import_data.auto_generate_collision = False
options.static_mesh_import_data.generate_lightmap_u_vs = False
options.static_mesh_import_data.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
editor = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.new_object(unreal.StaticMeshEditorSubsystem)
# When each simpler model takes over: how much of the screen the building fills. The game's containers have .2-.3 for their first.
SCREEN = [1.0, .25, .08]


def model(name, bounds, boxes):
    """bounds and boxes are what make-models.py built, in the building's axes (docs/design.md)."""
    mesh = import_file("SM_Hyperstorage%s.obj" % name, "Models", options)
    found = [str(slot.material_slot_name) for slot in mesh.static_materials]
    want = {"light": lights["Chosen" if name.endswith("Gauge") else "Any"]} if name.startswith("Port") or name.endswith(("Gauge", "Band")) else slots
    if not found or not set(found) <= set(want):
        raise RuntimeError("%s has the material slots %s" % (name, found))
    for index, slot in enumerate(found):
        mesh.set_material(index, want[slot])
    box = mesh.get_bounding_box()
    for got, wanted in zip((box.min, box.max), bounds):
        if max(abs(a - b) for a, b in zip((got.x, got.y, got.z), wanted)) > 2:
            raise RuntimeError("%s was imported with the wrong size or axes: %s" % (name, box))
    if want is slots:  # our own, not Unreal's reducer, which bends the port frames
        for level in range(1, len(SCREEN)):
            if editor.import_lod(mesh, level, str(assets / "lods" / ("SM_Hyperstorage%s_LOD%d.obj" % (name, level)))) != level:
                raise RuntimeError("Could not import LOD %d of %s" % (level, name))
            for section in range(mesh.get_num_sections(level)):
                if editor.get_lod_material_slot(mesh, level, section) >= len(found):
                    raise RuntimeError("LOD %d of %s has a material of its own" % (level, name))
        if not editor.set_lod_screen_sizes(mesh, SCREEN):
            raise RuntimeError("Could not set when the LODs of %s show" % name)
    # Boxes, for the build gun, the Use key and the player to hit.
    editor.remove_collisions(mesh)
    geometry = unreal.KAggregateGeom()
    elements = []
    for centre, size, turn, yaw in boxes:
        element = unreal.KBoxElem()
        element.set_editor_property("center", unreal.Vector(*centre))
        for axis, length in zip(("x", "y", "z"), size):
            element.set_editor_property(axis, length)
        element.set_editor_property("rotation", unreal.Rotator(roll=0, pitch=-turn, yaw=yaw))
        elements.append(element)
    geometry.set_editor_property("box_elems", elements)
    mesh.get_editor_property("body_setup").set_editor_property("agg_geom", geometry)
    if editor.get_simple_collision_count(mesh) != len(boxes):
        raise RuntimeError("%s did not keep its collision boxes" % name)
    save(mesh)


for name, about in built["models"].items():
    model(name, about["bounds"], about["boxes"])


def ui_icon(name):
    icon = import_file("icons/T_%s.png" % name, "Icons")
    icon.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    icon.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    # Mips, as the game's own icons have: the build menu draws them at about 85 px, and without mips they look jagged.
    icon.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    icon.set_editor_property("never_stream", True)
    save(icon)


for name in (n for n in built["models"] if not n.endswith(("Gauge", "Band", "Ring", "Frame")) and not n.startswith("Port")):
    for size in (256, 512):
        ui_icon("Hyperstorage%s_%d" % (name, size))

ui_icon("HyperCategory_128")  # the shared Hyper build menu tab: keep the mods' copies alike
unreal.log("Hyperstorage: models and icons created")

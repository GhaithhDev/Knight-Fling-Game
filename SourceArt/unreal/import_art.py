"""Brings SourceArt/export into the project and builds the master materials.

    UnrealEditor-Cmd.exe KnightFling.uproject -run=pythonscript -script="SourceArt/unreal/import_art.py"
        -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -AllowCommandletRendering -unattended -nosplash

Creates or replaces, under /Game/Art:
  Textures/T_DetailA, T_DetailB, T_Clouds    pattern sheets painted by textures.py
  Materials/MPC_Art      colours that change with the zone (written every frame by AFlingEnvironment)
  Materials/M_Toon       every lit surface: vertex colour x painted pattern, one hard steel highlight, wind
  Materials/M_Glow       the same without lighting: flames, lava, backdrops, slash strokes
  Materials/M_Sky        gradient sky with flat painted clouds
  Materials/PP_Ink       turns lighting into flat tones, then draws haze, ink outlines and paper grain
  Meshes/SM_<Name>       one mesh per model, material slots matched by name
  Pictures/UI_<Name>     the parchment and the icons on the maps, painted by map_art.py

Pass "materials", "meshes" or "pictures" as a script argument to rebuild only that part.
"""
import glob
import os
import sys

import unreal

ROOT = "/Game/Art"
EXPORT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "export"))
tools = unreal.AssetToolsHelpers.get_asset_tools()
assets = unreal.EditorAssetLibrary
graph = unreal.MaterialEditingLibrary


# -- materials ---------------------------------------------------------------------------------------

# Defaults only matter in the editor; the game writes them from Project Settings > Knight Fling > Visuals.
ZONE_COLORS = {
    "ToKeyWS": (-0.5, -0.35, 0.79, 0), "ZoneTint": (1, 1, 1, 1), "HazeColor": (0.75, 0.75, 0.7, 1),
    "SkyTop": (0.30, 0.47, 0.75, 1), "SkyHorizon": (1.0, 0.78, 0.56, 1), "CloudLight": (1.0, 0.85, 0.65, 1), "CloudShade": (0.72, 0.66, 0.64, 1),
}

DECODE_PATTERN = """
// Vertex colours are painted in sRGB; UV1.x picks which painted pattern lies on the surface.
float3 painted = Paint * (Paint * (Paint * 0.305306011 + 0.682171111) + 0.012522878);
int index = (int)round(Pick.x * 10.0);
float pattern = 0.5;
if (index >= 1 && index <= 4) pattern = SheetA[index - 1];
else if (index >= 5) pattern = SheetB[index - 5];
return painted * Tint.rgb * (pattern * 2.0);
"""

STEEL_HIGHLIGHT = """
// One hard-edged highlight, only where the vertex alpha marks steel (art guide page 6).
float facing = dot(normalize(Normal), normalize(normalize(ToKey.xyz) + Camera));
return lerp(Base, float3(1.0, 0.87, 0.68), smoothstep(0.90, 0.95, facing) * SteelMask * 0.85);
"""

WIND = """
// "precise" keeps the depth pass and the colour pass on exactly the same position; otherwise triangles go black.
// Unreal flips V on import, so a sway of 0 arrives as 1.
precise float weight = saturate(1.0 - FlippedSway) * Amount;
precise float swing = sin(Time * 3.1 + World.x * 0.006 + World.y * 0.004) + 0.5 * sin(Time * 7.3 + World.z * 0.02);
return float3(0.8, 0.5, 0.1) * swing * weight;
"""

SKY = """
float3 dir = normalize(-Camera);
float up = saturate(dir.z);
float3 sky = lerp(SkyHorizon.rgb, SkyTop.rgb, smoothstep(0.0, 0.32, up));
// Clouds are laid on a cylinder and flattened toward the horizon so they sit in long low bands.
float2 uv = float2(atan2(dir.y, dir.x) / 6.2831853 * 3.0 + Time * 0.0006, 0.93 - pow(up, 0.75) * 1.15);
float4 cloud = Texture2DSampleLevel(Sheet, SheetSampler, uv, 0);
float3 painted = lerp(CloudShade.rgb, CloudLight.rgb, cloud.g);
return lerp(sky, painted, cloud.r * smoothstep(0.0, 0.05, up) * 0.95);
"""

INK = """
// Scene texture ids: 1 depth, 5 base colour, 8 normal, 14 this pass's input, 23 shading model, 25 custom stencil.
float2 uv = GetDefaultSceneTextureUV(Parameters, 1);
float4 scene = SceneTextureLookup(uv, 14, false);
float3 base = SceneTextureLookup(uv, 5, false).rgb;
float depth = SceneTextureLookup(uv, 1, false).r;
bool lit = SceneTextureLookup(uv, 23, false).r > 0.5;
int stencil = (int)round(SceneTextureLookup(uv, 25, false).r);
float3 color = scene.rgb;

if (lit)
{
    // How much light reached the surface, whatever its colour: sun, shadows and torches together.
    const float3 luma = float3(0.30, 0.59, 0.11);
    float3 light = scene.rgb / max(base, 0.01) / KeyBrightness;
    float amount = dot(scene.rgb, luma) / max(dot(base, luma), 0.005) / KeyBrightness;
    float low = smoothstep(ToneSteps.x - ToneSoftness, ToneSteps.x + ToneSoftness, amount);
    float high = smoothstep(ToneSteps.y - ToneSoftness, ToneSteps.y + ToneSoftness, amount);
    float3 tone = lerp(lerp(ShadeTone.rgb, MiddleTone.rgb, low), float3(1, 1, 1), high);
    float3 hue = clamp(light / max(dot(light, luma), 0.02), 0.0, 2.2);
    // Strongly coloured light (a torch) also washes out the surface's own hue, so warm light on blue stone reads warm, not grey.
    float wash = saturate((max(hue.r, max(hue.g, hue.b)) - min(hue.r, min(hue.g, hue.b)) - 0.5) * 0.8) * low * LightHue;
    float3 surface = lerp(base, dot(base, luma) * 1.8, wash);
    color = surface * tone * lerp(float3(1, 1, 1), hue, low * LightHue) * ZoneTint.rgb;
    float haze = saturate((depth - Haze.x) / max(Haze.y - Haze.x, 1.0));
    color = lerp(color, HazeColor.rgb, haze * Haze.z);
}

if (stencil != 255)
{
    float2 px = View.BufferSizeAndInvSize.zw * InkWidth * View.ViewSizeAndInvSize.y / 1080.0;
    if (stencil == 1) px *= HeroInk;
    float3 normal = SceneTextureLookup(uv, 8, false).xyz;
    float2 offsets[4] = { float2(1, 0), float2(0, 1), float2(0.7, 0.7), float2(0.7, -0.7) };
    float edge = 0.0, nearest = depth;
    for (int i = 0; i < 4; ++i)
    {
        float2 a = uv + offsets[i] * px, b = uv - offsets[i] * px;
        float da = SceneTextureLookup(a, 1, false).r, db = SceneTextureLookup(b, 1, false).r;
        nearest = min(nearest, min(da, db));
        // Second difference, so a floor seen at a grazing angle is not an edge.
        edge = max(edge, smoothstep(0.02, 0.05, abs(da + db - 2.0 * depth) / min(depth, min(da, db))));
        if (lit)
        {
            float3 na = SceneTextureLookup(a, 8, false).xyz, nb = SceneTextureLookup(b, 8, false).xyz;
            edge = max(edge, smoothstep(0.35, 0.7, 1.0 - dot(na, nb)) * CreaseInk);
            float3 step = abs(sqrt(SceneTextureLookup(a, 5, false).rgb) - sqrt(SceneTextureLookup(b, 5, false).rgb));
            edge = max(edge, smoothstep(0.16, 0.30, max(step.r, max(step.g, step.b))) * CreaseInk);
        }
    }
    edge *= 1.0 - smoothstep(InkFade.x, InkFade.y, nearest);
    color = lerp(color, InkColor.rgb, edge * InkColor.a);
}

float2 screen = GetViewportUV(Parameters) * float2(View.ViewSizeAndInvSize.x * View.ViewSizeAndInvSize.w, 1.0);
float grain = Texture2DSampleLevel(Paper, PaperSampler, screen * 1.4, 0).b;
return color * (1.0 + (grain - 0.5) * GrainStrength);
"""


def material(name, **properties):
    path = f"{ROOT}/Materials/{name}"
    if assets.does_asset_exist(path):
        asset = assets.load_asset(path)
        graph.delete_all_material_expressions(asset)
    else:
        asset = tools.create_asset(name, f"{ROOT}/Materials", unreal.Material, unreal.MaterialFactoryNew())
    for key, value in properties.items():
        asset.set_editor_property(key, value)
    return asset


def node(mat, kind, x, y, **properties):
    made = graph.create_material_expression(mat, kind, x, y)
    for key, value in properties.items():
        made.set_editor_property(key, value)
    return made


def custom(mat, code, inputs, x, y, output=unreal.CustomMaterialOutputType.CMOT_FLOAT3):
    """A Custom HLSL node; inputs maps an input name to (expression, output pin)."""
    made = node(mat, unreal.MaterialExpressionCustom, x, y, code=code.strip(), output_type=output)
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    made.set_editor_property("inputs", pins)
    for name, (source, pin) in inputs.items():
        if not graph.connect_material_expressions(source, pin, made, name):
            raise RuntimeError(f"{mat.get_name()}: could not connect '{name}'")
    return made


def finish(mat):
    graph.recompile_material(mat)
    assets.save_loaded_asset(mat)
    unreal.log(f"ART material {mat.get_name()} two sided {mat.get_editor_property('two_sided')}")


def build_collection():
    path = f"{ROOT}/Materials/MPC_Art"
    if assets.does_asset_exist(path):
        collection = assets.load_asset(path)
    else:
        collection = tools.create_asset("MPC_Art", f"{ROOT}/Materials", unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    known = {str(p.get_editor_property("parameter_name")): p for p in collection.get_editor_property("vector_parameters")}
    vectors = []
    for name, value in ZONE_COLORS.items():
        entry = known.get(name) or unreal.CollectionVectorParameter()
        entry.set_editor_property("parameter_name", name)
        entry.set_editor_property("default_value", unreal.LinearColor(*value))
        vectors.append(entry)
    collection.set_editor_property("vector_parameters", vectors)
    assets.save_loaded_asset(collection)
    return collection


def zone(mat, collection, name, x, y):
    made = node(mat, unreal.MaterialExpressionCollectionParameter, x, y)
    made.set_editor_property("collection", collection)
    made.set_editor_property("parameter_name", name)
    return made


def texture(name):
    return assets.load_asset(f"{ROOT}/Textures/{name}")


def linear_sample(mat, name, x, y):
    return node(mat, unreal.MaterialExpressionTextureSample, x, y, texture=texture(name),
                sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)


def surface_color(mat):
    paint = node(mat, unreal.MaterialExpressionVertexColor, -1200, 0)
    pick = node(mat, unreal.MaterialExpressionTextureCoordinate, -1200, 200, coordinate_index=1)
    tint = node(mat, unreal.MaterialExpressionVectorParameter, -1200, 300, parameter_name="Tint", default_value=unreal.LinearColor(1, 1, 1, 1))
    sheet_a, sheet_b = linear_sample(mat, "T_DetailA", -1200, 480), linear_sample(mat, "T_DetailB", -1200, 720)
    base = custom(mat, DECODE_PATTERN, {"Paint": (paint, ""), "Pick": (pick, ""), "Tint": (tint, ""), "SheetA": (sheet_a, "RGBA"), "SheetB": (sheet_b, "RGBA")}, -800, 100)
    return base, paint, pick


def add_wind(mat, pick):
    time = node(mat, unreal.MaterialExpressionTime, -800, 900)
    world = node(mat, unreal.MaterialExpressionWorldPosition, -800, 980)
    sway = node(mat, unreal.MaterialExpressionComponentMask, -800, 1080, r=False, g=True, b=False, a=False)
    graph.connect_material_expressions(pick, "", sway, "")
    amount = node(mat, unreal.MaterialExpressionScalarParameter, -800, 1180, parameter_name="SwayCm", default_value=9.0)
    wind = custom(mat, WIND, {"Time": (time, ""), "World": (world, ""), "FlippedSway": (sway, ""), "Amount": (amount, "")}, -400, 950)
    graph.connect_material_property(wind, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)


def build_toon(collection):
    mat = material("M_Toon", two_sided=True, used_with_instanced_static_meshes=True, used_with_spline_meshes=True)
    base, paint, pick = surface_color(mat)
    highlight = custom(mat, STEEL_HIGHLIGHT, {
        "Base": (base, ""), "SteelMask": (paint, "A"), "ToKey": (zone(mat, collection, "ToKeyWS", -800, 400), ""),
        "Normal": (node(mat, unreal.MaterialExpressionPixelNormalWS, -800, 520), ""),
        "Camera": (node(mat, unreal.MaterialExpressionCameraVectorWS, -800, 600), "")}, -400, 100)
    graph.connect_material_property(highlight, "", unreal.MaterialProperty.MP_BASE_COLOR)
    for value, target in ((1.0, unreal.MaterialProperty.MP_ROUGHNESS), (0.0, unreal.MaterialProperty.MP_SPECULAR)):
        graph.connect_material_property(node(mat, unreal.MaterialExpressionConstant, -400, 400, r=value), "", target)
    add_wind(mat, pick)
    finish(mat)


def build_glow():
    mat = material("M_Glow", two_sided=True, used_with_instanced_static_meshes=True, used_with_spline_meshes=True, shading_model=unreal.MaterialShadingModel.MSM_UNLIT)
    base, _, pick = surface_color(mat)
    graph.connect_material_property(base, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    add_wind(mat, pick)
    finish(mat)


def build_sky(collection):
    mat = material("M_Sky", two_sided=True, shading_model=unreal.MaterialShadingModel.MSM_UNLIT)
    inputs = {name: (zone(mat, collection, name, -800, 120 * i), "") for i, name in enumerate(("SkyTop", "SkyHorizon", "CloudLight", "CloudShade"))}
    inputs["Camera"] = (node(mat, unreal.MaterialExpressionCameraVectorWS, -800, 500), "")
    inputs["Time"] = (node(mat, unreal.MaterialExpressionTime, -800, 580), "")
    inputs["Sheet"] = (node(mat, unreal.MaterialExpressionTextureObject, -800, 660, texture=texture("T_Clouds"), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR), "")
    graph.connect_material_property(custom(mat, SKY, inputs, -400, 200), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(mat)


def build_ink(collection):
    mat = material("PP_Ink", material_domain=unreal.MaterialDomain.MD_POST_PROCESS, blendable_location=unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_DOF)
    inputs = {name: (zone(mat, collection, name, -900, 110 * i), "") for i, name in enumerate(("ZoneTint", "HazeColor"))}
    # Look values: set at runtime from Project Settings > Knight Fling > Visuals.
    scalars = {"KeyBrightness": 1.0, "ToneSoftness": 0.03, "LightHue": 0.6, "InkWidth": 1.0, "HeroInk": 1.4, "CreaseInk": 0.8, "GrainStrength": 0.08}
    vectors = {"ToneSteps": (0.10, 0.55, 0, 0), "ShadeTone": (0.5, 0.42, 0.45, 1), "MiddleTone": (0.86, 0.8, 0.8, 1),
               "Haze": (6000, 40000, 0.75, 0), "InkColor": (0.041, 0.023, 0.018, 0.9), "InkFade": (9000, 30000, 0, 0)}
    for i, (name, value) in enumerate(scalars.items()):
        inputs[name] = (node(mat, unreal.MaterialExpressionScalarParameter, -900, 260 + 80 * i, parameter_name=name, default_value=value), "")
    for i, (name, value) in enumerate(vectors.items()):
        inputs[name] = (node(mat, unreal.MaterialExpressionVectorParameter, -1200, 260 + 120 * i, parameter_name=name, default_value=unreal.LinearColor(*value)), "RGBA")
    inputs["Paper"] = (node(mat, unreal.MaterialExpressionTextureObject, -900, 900, texture=texture("T_Clouds"), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR), "")
    # The HLSL reads these through SceneTextureLookup; wiring one of each tells the compiler to bind them.
    ids = unreal.SceneTextureId
    for i, (name, scene_id) in enumerate({
            "BindInput": ids.PPI_POST_PROCESS_INPUT0, "BindDepth": ids.PPI_SCENE_DEPTH, "BindBase": ids.PPI_BASE_COLOR, "BindNormal": ids.PPI_WORLD_NORMAL,
            "BindModel": ids.PPI_SHADING_MODEL_ID, "BindStencil": ids.PPI_CUSTOM_STENCIL}.items()):
        inputs[name] = (node(mat, unreal.MaterialExpressionSceneTexture, -1500, 200 * i, scene_texture_id=scene_id), "Color")
    graph.connect_material_property(custom(mat, INK, inputs, -400, 200), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(mat)


# -- imports --------------------------------------------------------------------------------------------

def import_file(path, folder, options=None):
    task = unreal.AssetImportTask()
    for key, value in {"filename": path, "destination_path": folder, "automated": True, "replace_existing": True, "save": True}.items():
        task.set_editor_property(key, value)
    if options:
        task.set_editor_property("options", options)
    tools.import_asset_tasks([task])
    return assets.load_asset(f"{folder}/{os.path.splitext(os.path.basename(path))[0]}")


def import_textures():
    for path in glob.glob(f"{EXPORT}/T_*.png"):
        sheet = import_file(path, f"{ROOT}/Textures")
        sheet.set_editor_property("srgb", False)
        sheet.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_BC7)
        sheet.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD)
        assets.save_loaded_asset(sheet)
        unreal.log(f"ART texture {sheet.get_name()}")


def import_pictures():
    for path in glob.glob(f"{EXPORT}/UI_*.png"):
        picture = import_file(path, f"{ROOT}/Pictures")
        wide, high = picture.blueprint_get_size_x(), picture.blueprint_get_size_y()
        # Shown far smaller than painted, so they need smaller copies; only square sheets can have them.
        copies = unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE if wide == high else unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS
        for key, value in {"srgb": True, "compression_settings": unreal.TextureCompressionSettings.TC_EDITOR_ICON,
                           "lod_group": unreal.TextureGroup.TEXTUREGROUP_UI, "mip_gen_settings": copies, "never_stream": True}.items():
            picture.set_editor_property(key, value)
        assets.save_loaded_asset(picture)
        unreal.log(f"ART picture {picture.get_name()} {wide} x {high}")


def mesh_options():
    options = unreal.FbxImportUI()
    for key, value in {"import_mesh": True, "import_materials": False, "import_textures": False, "import_as_skeletal": False,
                       "automated_import_should_detect_type": False, "mesh_type_to_import": unreal.FBXImportType.FBXIT_STATIC_MESH}.items():
        options.set_editor_property(key, value)
    data = options.get_editor_property("static_mesh_import_data")
    for key, value in {"combine_meshes": True, "auto_generate_collision": False, "generate_lightmap_u_vs": False, "build_nanite": False,
                       "vertex_color_import_option": unreal.VertexColorImportOption.REPLACE,
                       "normal_import_method": unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS}.items():
        data.set_editor_property(key, value)
    return options


def import_meshes(only=None):
    slots = {"Toon": assets.load_asset(f"{ROOT}/Materials/M_Toon"), "Glow": assets.load_asset(f"{ROOT}/Materials/M_Glow")}
    for path in sorted(glob.glob(f"{EXPORT}/SM_*.fbx")):
        if only and os.path.basename(path)[3:-4] not in only:
            continue
        mesh = import_file(path, f"{ROOT}/Meshes", mesh_options())
        for index, slot in enumerate(mesh.get_editor_property("static_materials")):
            name = str(slot.get_editor_property("material_slot_name")).split(".")[0]
            mesh.set_material(index, slots[name])
        assets.save_loaded_asset(mesh)
        box = mesh.get_bounding_box()
        unreal.log(f"ART mesh {mesh.get_name()} min {box.min.x:.0f},{box.min.y:.0f},{box.min.z:.0f} max {box.max.x:.0f},{box.max.y:.0f},{box.max.z:.0f}")


def main():
    wanted = [a for a in sys.argv[1:] if not a.startswith("-")]
    # The classic FBX importer keeps our vertex colours, normals and scale exactly as exported.
    unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
    if not wanted or "materials" in wanted:
        import_textures()
        collection = build_collection()
        build_toon(collection)
        build_glow()
        build_sky(collection)
        build_ink(collection)
    if not wanted or "pictures" in wanted:
        import_pictures()
    names = [w for w in wanted if w not in ("materials", "meshes", "pictures")]
    if not wanted or "meshes" in wanted or names:
        import_meshes(names)


main()

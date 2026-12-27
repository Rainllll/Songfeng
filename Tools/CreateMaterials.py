"""Build the Songfeng surface, lighting and translucent materials.
Run with UnrealEditor-Cmd and the Songfeng project open, using -ExecutePythonScript.
The material assets referenced by the board keep their existing paths.
"""
from pathlib import Path
import unreal as ue

ed = ue.EditorAssetLibrary
lib = ue.MaterialEditingLibrary
tools = ue.AssetToolsHelpers.get_asset_tools()
pin = ue.MaterialProperty
source = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())) / "Tools" / "Materials"

def node(m, cls, x, y, **fields):
    n = lib.create_material_expression(m, cls, x, y)
    assert n, cls
    for k, v in fields.items():
        n.set_editor_property(k, v)
    return n

def plug(expr, port, prop):
    assert lib.connect_material_property(expr, port, prop), str(prop)

def link(a, out, b, target):
    assert lib.connect_material_expressions(a, out, b, target), (out, target)

def material(name, code=None, intensity=1.0, two_sided=False):
    path = '/Game/Art/' + name
    ue.log('PINE_SURFACE rebuilding '+name)
    prev = None
    if ed.does_asset_exist(path):
        m = ed.load_asset(path)
        assert isinstance(m, ue.Material)
        prev = lib.get_material_property_input_node(m, pin.MP_BASE_COLOR if code else pin.MP_EMISSIVE_COLOR)
    else:
        m = tools.create_asset(name, '/Game/Art', ue.Material, ue.MaterialFactoryNew())
    m.set_editor_property('two_sided', two_sided)
    m.set_editor_property('shading_model', ue.MaterialShadingModel.MSM_DEFAULT_LIT if code else ue.MaterialShadingModel.MSM_UNLIT)
    if code and isinstance(prev, ue.MaterialExpressionCustom):
        text = (source / code).read_text(encoding='utf-8-sig')
        if prev.get_editor_property('code') == text:
            return m
        prev.set_editor_property('code', text)
        lib.recompile_material(m)
        assert ed.save_loaded_asset(m, False), path
        ue.log('PINE_SURFACE shader updated ' + path)
        return m
    if not code and isinstance(prev, ue.MaterialExpressionMultiply):
        if abs(prev.get_editor_property('const_b')-intensity) < 1e-5:
            return m
        prev.set_editor_property('const_b', intensity)
        lib.recompile_material(m)
        assert ed.save_loaded_asset(m, False), path
        ue.log('PINE_SURFACE brightness updated ' + path)
        return m
    vertex = prev if isinstance(prev, ue.MaterialExpressionVertexColor) else node(m, ue.MaterialExpressionVertexColor, -1024, -200)
    if code:
        shader = (source / code).read_text(encoding='utf-8-sig')
        speed = node(m, ue.MaterialExpressionTime, -1024, 480)
        point = node(m, ue.MaterialExpressionWorldPosition, -1024, 15)
        normal = node(m, ue.MaterialExpressionPixelNormalWS, -1024, 175)
        eye = node(m, ue.MaterialExpressionCameraVectorWS, -1024, 345)
        args = [
            ('Pigment', vertex, ''), ('FinishCode', vertex, 'A'), ('Place', point, ''),
            ('Facing', normal, ''), ('EyeDir', eye, ''), ('Seconds', speed, '')
        ]
        names = []
        for key, _, _ in args:
            inp = ue.CustomInput()
            inp.set_editor_property('input_name', key)
            names.append(inp)
        outs = []
        types = ue.CustomMaterialOutputType
        channels = [
            ('BounceLight', types.CMOT_FLOAT3, pin.MP_EMISSIVE_COLOR),
            ('Microsurface', types.CMOT_FLOAT1, pin.MP_ROUGHNESS),
            ('Spec', types.CMOT_FLOAT1, pin.MP_SPECULAR),
            ('MetalAmount', types.CMOT_FLOAT1, pin.MP_METALLIC)
        ]
        for key, t, _ in channels:
            v = ue.CustomOutput()
            v.set_editor_property('output_name', key)
            v.set_editor_property('output_type', t)
            outs.append(v)
        expr = node(m, ue.MaterialExpressionCustom, -620, -180,
                    inputs=names, additional_outputs=outs, output_type=types.CMOT_FLOAT3,
                    description='Pine Pass  /  '+code, code=shader)
        for key, src, port in args:
            link(src, port, expr, key)
        plug(expr, '', pin.MP_BASE_COLOR)
        for key, _, prop in channels:
            plug(expr, key, prop)
    else:
        mult = node(m, ue.MaterialExpressionMultiply, -370, -150, const_b=intensity)
        link(vertex, '', mult, 'A')
        plug(mult, '', pin.MP_EMISSIVE_COLOR)
    lib.layout_material_expressions(m)
    lib.recompile_material(m)
    assert ed.save_loaded_asset(m, False), path
    ue.log('PINE_SURFACE saved ' + path)
    return m

material('M_StoneLeaf', code='Hillside.hlsl')
material('M_Fabric', code='Miniature.hlsl', two_sided=True)
material('M_Daylight', intensity=1.04, two_sided=True)
material('M_Spark', intensity=3.65, two_sided=True)
# Additional translucent section on the overlay mesh. Use alpha as coverage only here.
if not ed.does_asset_exist('/Game/Art/M_Wash'):
    veil = tools.create_asset('M_Wash', '/Game/Art', ue.Material, ue.MaterialFactoryNew())
    veil.set_editor_property('two_sided', True)
    veil.set_editor_property('blend_mode', ue.BlendMode.BLEND_TRANSLUCENT)
    veil.set_editor_property('shading_model', ue.MaterialShadingModel.MSM_UNLIT)
    soft = node(veil, ue.MaterialExpressionVertexColor, -300, -100)
    plug(soft, '', pin.MP_EMISSIVE_COLOR)
    plug(soft, 'A', pin.MP_OPACITY)
    lib.layout_material_expressions(veil)
    lib.recompile_material(veil)
    assert ed.save_loaded_asset(veil, False)
    ue.log('PINE_SURFACE saved /Game/Art/M_Wash')
ue.log('PINE_SURFACE complete')

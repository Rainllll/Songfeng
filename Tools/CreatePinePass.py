"""Place the runtime table in the editor map. No generated vertices are saved."""
import unreal as ue
ed=ue.EditorAssetLibrary
levels=ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors=ue.get_editor_subsystem(ue.EditorActorSubsystem)
world=ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
path='/Game/Maps/PinePass'
if not ed.does_asset_exist(path):
    assert levels.new_level(path)
else:
    assert levels.load_level(path)
cls=ue.load_class(None,'/Script/Songfeng.PassTable')
assert cls
def ensure_one(kind,pos,label):
    existing=[a for a in actors.get_all_level_actors() if a.get_class()==kind or (isinstance(kind,type) and isinstance(a,kind))]
    obj=existing[0] if existing else actors.spawn_actor_from_class(kind,pos,ue.Rotator())
    obj.set_actor_label(label)
    obj.set_actor_location(pos,False,True)
    return obj
ensure_one(ue.PlayerStart, ue.Vector(0,0,200), 'Player')
scene=ensure_one(cls, ue.Vector(0,0,0), 'Songfeng  |  Pine Pass')
world.set_level_viewport_camera_info(ue.Vector(0,1600,2290),ue.Rotator(roll=0,pitch=-54,yaw=-90))
for c in scene.get_components_by_class(ue.ProceduralMeshComponent):
    c.clear_all_mesh_sections()
world.get_editor_world().modify()
levels.save_current_level()
ue.log('PINE_MAP OK')

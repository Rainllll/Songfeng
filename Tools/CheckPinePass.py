import unreal as ue
levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
cls = ue.load_class(None, '/Script/Songfeng.PassTable')
all_actors = actors.get_all_level_actors()
tables = [a for a in all_actors if a.get_class() == cls]
starts = [a for a in all_actors if isinstance(a, ue.PlayerStart)]
ue.log('PINE_MAP actors: ' + ', '.join(a.get_class().get_name() for a in all_actors))
assert len(tables) == len(starts) == 1, (tables, starts)
meshes = tables[0].get_components_by_class(ue.ProceduralMeshComponent)
counts = [m.get_num_sections() for m in meshes]
ue.log("PINE_MAP checks: tables={} starts={} sections={}".format(len(tables),len(starts), counts))
assert len(meshes) == 9 and counts[0] > 0 and counts[3] > 0 and counts[6] > 0
assert counts[1] >= 2 and counts[4] >= 2, counts
for art in ['M_StoneLeaf','M_Fabric','M_Daylight','M_Spark','M_Wash']:
    assert ue.EditorAssetLibrary.does_asset_exist('/Game/Art/'+art)
ue.log('PINE_MAP verified')

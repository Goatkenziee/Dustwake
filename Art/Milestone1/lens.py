"""The see-through glass for the sights in front of the player's own eye:  make.sh script lens"""
from pathlib import Path

import unreal

exec((Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())) / 'Art/Milestone1/materials.py').read_text('utf-8').split('def main')[0])

g = Graph('M_Lens', shading_model=u.MaterialShadingModel.MSM_UNLIT, blend_mode=u.BlendMode.BLEND_TRANSLUCENT, two_sided=True)
bore = g.node('Constant3Vector', -1300, constant=u.LinearColor(1, 0, 0, 0))
axis = g.node('Transform', -1100, transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
              transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
g.link(bore, '', axis, '')
here = g.node('WorldPosition', -1100, world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_CAMERA_RELATIVE)
glass = g.code('lens.hlsl', {'WP': (here, ''), 'Axis': (axis, ''), 'VN': g.facing(), 'Mark': g.vector('Mark', (.115, 1.12, .042), True),
                             'Ink': g.vector('Ink', (1., .30, .05)), 'Coat': g.vector('Coat', (.95, .55, .22)), 'Power': g.scalar('Power', 7.)}, 3, [('Fade', 1)])
g.out(glass, 'return', 'GLOW')
g.out(glass, 'Fade', 'FADE')
M.recompile_material(g.mat)
A.save_loaded_asset(g.mat, False)
print('WORLD material M_Lens')
print('WORLD complete')
print('WORLD complete')

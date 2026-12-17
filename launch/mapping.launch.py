"""Launch the FAST-LIVO2 mapping node (and optionally RViz) from a config folder.

A config folder holds params.yaml and camera.yaml. Pick one with `config:=<name>`;
it is looked up in `config_dir`, which defaults to $FAST_LIVO_CONFIG_DIR and then
to the package's installed presets. Use params_file/camera_file to point anywhere.
"""

import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, OpaqueFunction
from launch.conditions import IfCondition
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node

PKG = 'fast_livo'


def _default_config_dir():
    env = os.environ.get('FAST_LIVO_CONFIG_DIR')
    if env:
        return env
    return os.path.join(get_package_share_directory(PKG), 'config')


def _nodes(context):
    def arg(name):
        return LaunchConfiguration(name).perform(context)

    folder = os.path.join(arg('config_dir'), arg('config'))
    params_file = arg('params_file') or os.path.join(folder, 'params.yaml')
    camera_file = arg('camera_file') or os.path.join(folder, 'camera.yaml')
    for path in (params_file, camera_file):
        if not os.path.isfile(path):
            raise FileNotFoundError(f'fast_livo config file not found: {path}')

    overrides = {'use_sim_time': arg('use_sim_time').lower() == 'true'}
    if arg('output_dir'):
        overrides['common.output_dir'] = arg('output_dir')

    rviz_config = arg('rviz_config') or os.path.join(
        get_package_share_directory(PKG), 'rviz', 'default.rviz')

    return [
        Node(
            package=PKG,
            executable='fastlivo_mapping',
            name='laserMapping',
            parameters=[params_file, camera_file, overrides],
            output='screen',
        ),
        Node(
            condition=IfCondition(LaunchConfiguration('use_rviz')),
            package='rviz2',
            executable='rviz2',
            name='rviz2',
            arguments=['-d', rviz_config],
            parameters=[{'use_sim_time': overrides['use_sim_time']}],
            output='screen',
        ),
    ]


def generate_launch_description():
    args = [
        DeclareLaunchArgument('config', default_value='avia',
                              description='Config folder name inside config_dir'),
        DeclareLaunchArgument('config_dir', default_value=_default_config_dir(),
                              description='Directory containing config folders'),
        DeclareLaunchArgument('params_file', default_value='',
                              description='Override: path to params.yaml'),
        DeclareLaunchArgument('camera_file', default_value='',
                              description='Override: path to camera.yaml'),
        DeclareLaunchArgument('output_dir', default_value='',
                              description='Where logs/PCD/Colmap output go '
                                          '(default: $ROS_HOME/fast_livo)'),
        DeclareLaunchArgument('use_sim_time', default_value='false',
                              description='Use /clock (set true when playing bags)'),
        DeclareLaunchArgument('use_rviz', default_value='false',
                              description='Start RViz2'),
        DeclareLaunchArgument('rviz_config', default_value='',
                              description='RViz config (default: rviz/default.rviz)'),
    ]
    return LaunchDescription(args + [OpaqueFunction(function=_nodes)])

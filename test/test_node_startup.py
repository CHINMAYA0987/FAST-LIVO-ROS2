"""Start fastlivo_mapping with a preset config and check it comes up and advertises its outputs."""

import os
import tempfile
import time
import unittest

import launch
import launch_ros.actions
import launch_testing
import launch_testing.actions
import launch_testing.asserts
import pytest
import rclpy

CONFIG_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'config')
OUTPUT_DIR = tempfile.mkdtemp(prefix='fast_livo_test_')


@pytest.mark.launch_test
def generate_test_description():
    node = launch_ros.actions.Node(
        package='fast_livo',
        executable='fastlivo_mapping',
        name='laserMapping',
        parameters=[
            os.path.join(CONFIG_DIR, 'ntu_viral', 'params.yaml'),
            os.path.join(CONFIG_DIR, 'ntu_viral', 'camera.yaml'),
            {'common.output_dir': OUTPUT_DIR},
        ],
        output='screen',
    )
    return launch.LaunchDescription([node, launch_testing.actions.ReadyToTest()]), {'mapper': node}


class TestNodeStartup(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        rclpy.init()
        cls.probe = rclpy.create_node('fast_livo_test_probe')

    @classmethod
    def tearDownClass(cls):
        cls.probe.destroy_node()
        rclpy.shutdown()

    def test_publishes_expected_topics(self, proc_info, mapper):
        expected = {'/aft_mapped_to_init', '/cloud_registered', '/path'}
        deadline = time.time() + 30.0
        found = set()
        while time.time() < deadline and not expected <= found:
            found = {name for name, _ in self.probe.get_topic_names_and_types()}
            time.sleep(0.5)
        self.assertTrue(expected <= found, f'missing topics: {expected - found}')
        proc_info.assertWaitForStartup(process=mapper, timeout=5)

    def test_writes_to_output_dir(self, mapper):
        deadline = time.time() + 30.0
        cov_log = os.path.join(OUTPUT_DIR, 'result', 'eee_01_cov.csv')
        while time.time() < deadline and not os.path.exists(cov_log):
            time.sleep(0.5)
        self.assertTrue(os.path.exists(cov_log), f'{cov_log} was not created')


@launch_testing.post_shutdown_test()
class TestShutdown(unittest.TestCase):

    def test_exit_code(self, proc_info):
        launch_testing.asserts.assertExitCodes(proc_info, allowable_exit_codes=[0, -2, -15])

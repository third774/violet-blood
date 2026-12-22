import unittest
from unittest.mock import patch
import smoke


class AppIdentity(unittest.TestCase):
    def test_similar_id_does_not_count_as_installed(self):
        listing = {'online': True, 'apps': [{'name': 'orbloom2', 'title': 'orbloom'}]}
        with patch('sys.argv', ['smoke.py', '--installed']), patch.object(
            smoke, 'ctl', side_effect=[{'emulatorOnline': True}, listing]
        ):
            with self.assertRaisesRegex(RuntimeError, 'Install Orbloom first'):
                smoke.main()

    def test_reserved_image_name_blocks_install(self):
        listing = {'online': True, 'apps': [], 'initfsAppNames': ['orbloom']}
        with patch('sys.argv', ['smoke.py']), patch.object(
            smoke, 'ctl', side_effect=[{'emulatorOnline': True}, listing]
        ):
            with self.assertRaisesRegex(RuntimeError, 'Refusing to overwrite'):
                smoke.main()

"""Regression test for the inputs to both optimisers. No game files or Blender needed."""

import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import model_levels as levels
import visible_sides as sides


class Poses(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.main = self.root / "base"
        self.pack = self.root / "overlay"
        self.buildings = self.pack / "models/building"
        self.buildings.mkdir(parents=True)
        for stem in ("WALL", "WALL_damaged", "WALL_damaged_lod1"):
            (self.buildings / (stem + ".glb")).touch()
        for pack in (self.main, self.pack):
            (pack / "variants").mkdir(parents=True)
        self.intact = self.pose(self.pack, "WALL")

    def pose(self, pack, key):
        p = pack / "variants" / (key + "_pose00.glb")
        p.touch()
        return [str(p)]

    def check_inputs(self, scarred):
        for tool in (sides.models, levels.work):
            entries = {name: (key, files) for name, _, files, _, key in tool(str(self.pack), [str(self.main)])}
            self.assertEqual(entries["building/WALL"], ("WALL", self.intact))
            self.assertEqual(entries["building/WALL_damaged"], ("WALL", scarred))
            if tool is sides.models:
                self.assertEqual(entries["building/WALL_damaged_lod1"], ("WALL", scarred))

    def test_existing_shared_poses(self):
        self.check_inputs(self.intact)

    def test_damage_has_its_own_node_names(self):
        self.check_inputs(self.pose(self.main, "WALL_damaged"))
        self.check_inputs(self.pose(self.pack, "WALL_damaged"))


if __name__ == "__main__":
    unittest.main()

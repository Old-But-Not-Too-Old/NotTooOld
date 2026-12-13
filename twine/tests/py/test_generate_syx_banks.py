import importlib.util
import os
import shutil
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import make_fixtures as fx  # noqa: E402

spec = importlib.util.spec_from_file_location(
    "gen", os.path.join(ROOT, "tools", "generate_syx_banks.py"))
gen = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gen)


class ParseTests(unittest.TestCase):
    def test_checksum(self):
        data = fx.make_bank_data(fx.names_for("X"))
        self.assertEqual(gen.dx7_checksum(data), fx.sysex_wrap(data)[4102])

    def test_raw_and_sysex_give_same_data(self):
        data = fx.make_bank_data(fx.names_for("X"))
        w = []
        self.assertEqual(gen.parse_syx(data, "a", w), [data])
        self.assertEqual(gen.parse_syx(fx.sysex_wrap(data), "a", w), [data])
        self.assertEqual(w, [])

    def test_bad_checksum_is_warning(self):
        data = fx.make_bank_data(fx.names_for("X"))
        w = []
        banks = gen.parse_syx(fx.sysex_wrap(data, bad_checksum=True), "a.syx", w)
        self.assertEqual(banks, [data])
        self.assertEqual(len(w), 1)

    def test_multi_bank(self):
        a = fx.make_bank_data(fx.names_for("A"), 1)
        b = fx.make_bank_data(fx.names_for("B"), 2)
        banks = gen.parse_syx(fx.sysex_wrap(a) + fx.sysex_wrap(b), "m", [])
        self.assertEqual(banks, [a, b])
        self.assertEqual(gen.parse_syx(a + b, "m", []), [a, b])

    def test_rejections(self):
        for raw in (b"", b"\xF0" + b"\x00" * 100, b"\x00" * 100,
                    bytes([0x80]) + b"\x00" * 4095, b"\x00" * (16 * 4104 + 4096)):
            with self.assertRaises(ValueError):
                gen.parse_syx(raw, "x", [])
        data = fx.make_bank_data(fx.names_for("X"))
        broken = bytearray(fx.sysex_wrap(data))
        broken[3] = 0x00                      # mauvais format-id
        with self.assertRaises(ValueError):
            gen.parse_syx(bytes(broken), "x", [])

    def test_patch_names(self):
        names = fx.names_for("Z")
        names[5] = 'a\x01b'
        got = gen.patch_names(fx.make_bank_data(names))
        self.assertEqual(got[0], "Z01")
        self.assertEqual(got[5], "a b")
        self.assertEqual(len(got), 32)

    def test_c_string_escaping(self):
        self.assertEqual(gen.c_string('A??/B"\\'), '"A\\?\\?/B\\"\\\\"')

    def test_natural_sort(self):
        names = ["10_b.syx", "2_a.syx", "1_c.syx"]
        self.assertEqual(sorted(names, key=gen.natural_key),
                         ["1_c.syx", "2_a.syx", "10_b.syx"])


class AssignTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp()
        fx.write_all(self.tmp)

    def tearDown(self):
        shutil.rmtree(self.tmp)

    def test_fixture_assignment(self):
        w = []
        slots = gen.assign(gen.collect(self.tmp, w), w)
        files = [s[0] if s else None for s in slots]
        self.assertEqual(files[0], "01_first.syx")
        self.assertEqual(files[1], "02_second.syx")
        self.assertEqual(files[2], "alpha.syx")            # premier libre, ordre alpha
        self.assertEqual(files[3], "multi.syx")
        self.assertEqual(files[4], "multi.syx")
        self.assertEqual(files[9], "10_tricky.syx")
        self.assertEqual(slots[3][1], "multi (1/2)")
        self.assertEqual(slots[4][1], "multi (2/2)")
        self.assertEqual(slots[0][1], "first")
        self.assertEqual(sum(1 for s in slots if s), 6)
        joined = "\n".join(w)
        for name in ("bad_size.syx", "highbyte.syx", "alpha.syx"):
            self.assertIn(name, joined)
        self.assertNotIn("notes.txt", joined)

    def test_pinned_conflict_is_error(self):
        with open(os.path.join(self.tmp, "02_dup.syx"), "wb") as f:
            f.write(fx.make_bank_data(fx.names_for("D")))
        w = []
        with self.assertRaises(gen.GenError):
            gen.assign(gen.collect(self.tmp, w), w)

    def test_pinned_multibank_overflow_is_error(self):
        os.remove(os.path.join(self.tmp, "multi.syx"))
        data = fx.make_bank_data(fx.names_for("P"))
        with open(os.path.join(self.tmp, "12_big.syx"), "wb") as f:
            f.write(data + data)
        w = []
        with self.assertRaises(gen.GenError):
            gen.assign(gen.collect(self.tmp, w), w)

    def test_more_than_12_banks_ignored_with_warning(self):
        for f in os.listdir(self.tmp):
            os.remove(os.path.join(self.tmp, f))
        data = fx.make_bank_data(fx.names_for("Q"))
        for i in range(14):
            with open(os.path.join(self.tmp, "b%02d.syx" % i), "wb") as f:
                f.write(data)
        w = []
        slots = gen.assign(gen.collect(self.tmp, w), w)
        self.assertEqual(sum(1 for s in slots if s), 12)
        self.assertEqual(len(w), 2)

    def test_main_is_idempotent_and_strict(self):
        out = os.path.join(self.tmp, "out")
        syx = os.path.join(self.tmp, "syx")
        os.makedirs(syx)
        data = fx.make_bank_data(fx.names_for("Q"))
        with open(os.path.join(syx, "a.syx"), "wb") as f:
            f.write(data)
        self.assertEqual(gen.main(["--syx-dir", syx, "--out-dir", out, "--strict"]), 0)
        p = os.path.join(out, "generated_syx_banks.cpp")
        m1 = os.path.getmtime(p)
        os.utime(p, (m1 - 100, m1 - 100))
        m1 = os.path.getmtime(p)
        self.assertEqual(gen.main(["--syx-dir", syx, "--out-dir", out]), 0)
        self.assertEqual(os.path.getmtime(p), m1)          # pas reecrit
        with open(os.path.join(syx, "bad.syx"), "wb") as f:
            f.write(b"junk")
        self.assertEqual(gen.main(["--syx-dir", syx, "--out-dir", out, "--strict"]), 1)

    def test_empty_dir_gives_empty_banks(self):
        empty = os.path.join(self.tmp, "empty")
        os.makedirs(empty)
        out = os.path.join(self.tmp, "o2")
        self.assertEqual(gen.main(["--syx-dir", empty, "--out-dir", out]), 0)
        with open(os.path.join(out, "generated_syx_banks.cpp")) as f:
            self.assertIn("kLoadedBankCount = 0", f.read())


if __name__ == "__main__":
    unittest.main()

from __future__ import annotations

import unittest

from unified_host.protocol import (
    FrameDecoder,
    ProtocolError,
    decode_binary_frame,
    decode_frame,
    decode_json,
    encode_binary_frame,
    encode_frame,
    encode_json,
    json_bytes,
    KIND_FRAME,
    KIND_JSON,
)


class ProtocolTests(unittest.TestCase):
    def test_json_roundtrip(self):
        original = {"type": "command", "id": 7, "text": "中文"}
        kind, payload = decode_frame(encode_json(original))
        self.assertEqual(kind, KIND_JSON)
        self.assertEqual(decode_json(payload), original)

    def test_frame_roundtrip(self):
        ppm = b"P6\n2 1\n255\n" + bytes((255, 0, 0, 0, 255, 0))
        kind, payload = decode_frame(encode_binary_frame(42, 2, 1, ppm))
        self.assertEqual(kind, KIND_FRAME)
        frame = decode_binary_frame(payload)
        self.assertEqual((frame.sequence, frame.width, frame.height, frame.ppm), (42, 2, 1, ppm))

    def test_incremental_decoder_handles_split_and_coalesced_frames(self):
        one = encode_json({"n": 1})
        two = encode_frame(KIND_FRAME, b"abc")
        decoder = FrameDecoder()
        self.assertEqual(decoder.feed(one[:5]), [])
        out = decoder.feed(one[5:] + two[:9])
        self.assertEqual(len(out), 1)
        out += decoder.feed(two[9:])
        self.assertEqual(len(out), 2)
        self.assertEqual(out[1], (KIND_FRAME, b"abc"))
        self.assertEqual(decoder.pending, 0)

    def test_bad_magic_and_length_are_rejected(self):
        with self.assertRaises(ProtocolError):
            FrameDecoder().feed(b"NOPE" + (0).to_bytes(4, "little") + (0).to_bytes(4, "little"))
        with self.assertRaises(ProtocolError):
            decode_frame(b"UBH1" + (1).to_bytes(4, "little") + (10).to_bytes(4, "little") + b"x")

    def test_json_requires_object(self):
        with self.assertRaises(ProtocolError):
            decode_json(json_bytes([]))


if __name__ == "__main__":
    unittest.main()

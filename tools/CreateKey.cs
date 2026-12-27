// Original procedural Create glyph. No game or icon-pack pixels are embedded.
// RSC8 layout reference: TochaRude/rdr2-dualsense, tools/rpf8/ytd.py (MIT).
using System;
using System.IO;
using System.IO.Compression;
using System.Security.Cryptography;

namespace DualSensePlus
{
    public static class CreateKey
    {
        // vStar925 PlayStation Icons Replacement 2.0, PS Buttons Dualsense.
        // The decoded hashes include the original 16-byte RSC8 header. Different
        // .NET runtimes can produce different valid DEFLATE encodings.
        const string Stock = "4263edef12295a0f8f727efc1704d1141a34d9206c5d02ea414bf81e8ea6ce7e";
        const string Created = "1eab6838ac1dbcbf6fcd1d470efb62f87cdf9f4f540dbda6833c1015b7e8369a";
        const int Size = 3080208;
        const int Header = 16;
        // Only valid after the exact input hash matches. button_39_img has
        // five BGRA8 levels. button_38_img (Options / map) is separate.
        const int BackOffset = 2359248;
        const int BackBytes = 21824;

        static string Digest(byte[] bytes)
        {
            using (var sha = SHA256.Create())
                return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "").ToLowerInvariant();
        }

        public static bool IsStock(byte[] input)
        {
            return input.Length == 600206 && Digest(input) == Stock;
        }

        static byte[] Decode(byte[] input)
        {
            if (input.Length <= Header || input.Length > 4 * 1024 * 1024 ||
                BitConverter.ToUInt32(input, 0) != 0x38435352 ||
                BitConverter.ToUInt32(input, 4) != 0x01000002 ||
                BitConverter.ToUInt32(input, 8) != 0x10000 ||
                BitConverter.ToUInt32(input, 12) != 0x2e0002)
                throw new InvalidDataException("Unsupported PS5 icon dictionary.");
            var data = new byte[Size];
            Buffer.BlockCopy(input, 0, data, 0, Header);
            using (var file = new MemoryStream(input, Header, input.Length - Header))
            using (var stream = new DeflateStream(file, CompressionMode.Decompress))
            {
                int pos = Header;
                while (pos < Size)
                {
                    int read = stream.Read(data, pos, Size - pos);
                    if (read == 0) throw new InvalidDataException("Truncated dictionary.");
                    pos += read;
                }
                if (stream.ReadByte() != -1) throw new InvalidDataException("Oversized dictionary.");
            }
            return data;
        }

        public static bool IsCreated(byte[] input)
        {
            try { return Digest(Decode(input)) == Created; }
            catch (InvalidDataException) { return false; }
        }

        static double Stroke(double x, double y, double ax, double ay, double bx, double by, double radius)
        {
            double dx = bx - ax, dy = by - ay;
            double f = Math.Max(0, Math.Min(1, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy)));
            x -= ax + dx * f;
            y -= ay + dy * f;
            return Math.Sqrt(x * x + y * y) - radius;
        }

        // A left-leaning capsule with three rays. Render each stored size
        // separately so the silhouette remains legible in small HUD prompts.
        static double Shape(double x, double y)
        {
            double d = Stroke(x, y, 29.8, 28.4, 33.8, 48.5, 9.8);
            d = Math.Min(d, Stroke(x, y, 27.1, 3.8, 28.6, 11.7, 2.45));
            d = Math.Min(d, Stroke(x, y, 11.4, 10.6, 18.1, 15.6, 2.45));
            return Math.Min(d, Stroke(x, y, 42.9, 6.7, 38.2, 13.2, 2.45));
        }

        static int Render(byte[] data, int pos, int n)
        {
            int aa = Math.Max(8, 256 / n);
            for (int y = 0; y < n; y++) for (int x = 0; x < n; x++)
            {
                double light = 0, opacity = 0;
                for (int j = 0; j < aa; j++) for (int i = 0; i < aa; i++)
                {
                    double u = (x + (i + 0.5) / aa) * 64 / n;
                    double v = (y + (j + 0.5) / aa) * 64 / n;
                    double d = Shape(u, v);
                    if (d <= 0) { light++; opacity++; }
                    else if (d <= 1.25) opacity += 0.97;
                    else if (Shape(u - 2.4, v - 3.1) < 0.8) opacity += 0.90;
                }
                byte value = opacity > 0 ? (byte)Math.Round(255 * light / opacity) : (byte)0;
                data[pos++] = value;
                data[pos++] = value;
                data[pos++] = value;
                data[pos++] = (byte)Math.Round(255 * opacity / (aa * aa));
            }
            return pos;
        }

        public static byte[] Build(byte[] input)
        {
            if (!IsStock(input)) throw new InvalidDataException("Unknown source icon pack.");
            var data = Decode(input);
            int pos = BackOffset;
            for (int n = 64; n >= 4; n /= 2) pos = Render(data, pos, n);
            if (pos != BackOffset + BackBytes || Digest(data) != Created)
                throw new InvalidDataException("Unexpected Create glyph output.");
            using (var packed = new MemoryStream())
            {
                packed.Write(data, 0, Header);
                using (var stream = new DeflateStream(packed, CompressionLevel.Optimal, true))
                    stream.Write(data, Header, data.Length - Header);
                return packed.ToArray();
            }
        }
    }
}

// SPDX-License-Identifier: GPL-3.0-only
// android/smk-rescue/test/run.sh: the app's protocol, checks and write against a simulated SMK-37 (its UBOOT, the loader,
// the NOR flash: a program only clears bits), with real packages.
package fm.jiant.smkrescue;

import java.io.IOException;
import java.nio.file.*;
import java.util.*;

public class SmkRescueTest {
    static int fails;
    static void ck(boolean ok, String w) { System.out.printf("%-100s %s%n", w, ok ? "ok" : "FAIL"); if (!ok) fails++; }
    interface Do { void go() throws Exception; }
    static String refused(Do d) { try { d.go(); return null; } catch (Exception e) { return e.getMessage() == null ? e.toString() : e.getMessage(); } }

    static class Sim implements JlUboot.Usb {
        byte[] fl; byte[] ram = new byte[JlUboot.LOADER_LEN]; boolean loader, ran; int cut = -1, writes, erases, badReads, stallFirst;
        Set<Integer> touched = new TreeSet<>();
        byte[] cdb, reply, tag; int len; boolean in; String err;
        ArrayDeque<byte[]> q = new ArrayDeque<>();
        Sim(byte[] f) { fl = f; }
        int be(int o) { return (cdb[o] & 0xFF) << 24 | (cdb[o + 1] & 0xFF) << 16 | (cdb[o + 2] & 0xFF) << 8 | (cdb[o + 3] & 0xFF); }
        void csw(int st) { byte[] s = new byte[13]; s[0] = 'U'; s[1] = 'S'; s[2] = 'B'; s[3] = 'S'; System.arraycopy(tag, 0, s, 4, 4); s[12] = (byte) st; q.add(s); }
        public void clearHalts() { q.clear(); }
        public int out(byte[] b, int n, int ms) {
            if (stallFirst > 0) { stallFirst--; return -1; }
            if (cdb == null) {
                if (n != 31 || b[0] != 'U' || b[1] != 'S' || b[2] != 'B' || b[3] != 'C') { err = "CBW"; return -1; }
                tag = Arrays.copyOfRange(b, 4, 8); len = (b[8] & 0xFF) | (b[9] & 0xFF) << 8; in = b[12] != 0;
                cdb = Arrays.copyOfRange(b, 15, 31);
                if (in) { byte[] r = answer(); cdb = null; if (r == null) return -1; q.add(r); csw(0); }
                return n;
            }
            int cmd = (cdb[0] & 0xFF) << 8 | (cdb[1] & 0xFF), a = be(2), c = (cdb[9] & 0xFF) | (cdb[10] & 0xFF) << 8;
            boolean ok = n == 512 && ((cdb[6] & 0xFF) << 8 | (cdb[7] & 0xFF)) == 512 && JlUboot.crc16(b, 0, n, 0) == c;
            if (cmd == 0xFB06 && ok && !loader) System.arraycopy(b, 0, ram, a - 0x1C02000, 512);
            else if (cmd == 0xFB04 && ok && loader) {
                if (cut == 0) { cdb = null; return -1; }
                if (cut > 0) cut--;
                writes++;
                for (int i = 0; i < 512; i++) fl[a + i] &= b[i];
                touched.add(a & ~0xFFF);
            } else ok = false;
            csw(ok ? 0 : 1); cdb = null;
            return n;
        }
        byte[] answer() {
            int cmd = (cdb[0] & 0xFF) << 8 | (cdb[1] & 0xFF);
            byte[] r = new byte[len];
            if (cdb[0] == 0x12) { System.arraycopy("WL80    UBOOT1.00       1.00".getBytes(), 0, r, 8, 28); return r; }
            r[0] = cdb[0]; r[1] = cdb[1];
            if (cmd == 0xFB08 && !loader) { loader = JlUboot.LOADER_SHA.equals(Smk.sha(ram, 0, ram.length)) && be(2) == 0x1C02000; return loader ? r : null; }
            if (!loader) return null;
            if (cmd == 0xFC14) { r[4] = 0x10; return r; }
            if (cmd == 0xFC09) { byte[] k = {0x0F, (byte) 0x98}; JlUboot.cipher(k); r[7] = k[0]; r[6] = k[1]; return r; }
            if (cmd == 0xFC0A) { r[2] = 1; r[4] = 0x14; r[5] = 0x60; r[6] = (byte) 0x85; return r; }
            if (cmd == 0xFC0C) { ran = true; return null; }
            if (cmd == 0xFB01) { if (cut == 0) return null; erases++; int a = be(2); Arrays.fill(fl, a, a + 4096, (byte) 0xFF); touched.add(a); return r; }
            if (cmd == 0xFD05) { int a = be(2); r = Arrays.copyOfRange(fl, a, a + len); if (badReads > 0) { badReads--; r[7] ^= 4; } return r; }
            return null;
        }
        public int in(byte[] b, int n, int ms) {
            byte[] r = q.poll();
            if (r == null) return -1;
            System.arraycopy(r, 0, b, 0, Math.min(n, r.length));
            return r.length;
        }
    }
    static byte[] rd(String p) throws IOException { return Files.readAllBytes(Path.of(p)); }
    static byte[] device(byte[] pkg) throws Exception {      // the package installed, its head, every other byte its own
        Smk.Image i = Smk.parse(pkg);
        byte[] d = new byte[0x100000];
        new Random(37).nextBytes(d);
        System.arraycopy(i.flash, 0, d, 0, i.end);
        return d;
    }
    static JlUboot up(Sim s, byte[] ld) throws IOException { JlUboot u = new JlUboot(s); u.inquiry(); u.start(ld); return u; }

    public static void main(String[] a) throws Exception {
        byte[] ld = rd(a[0]), old = rd(a[1]), neu = rd(a[2]), midi = rd(a[3]), elite = rd(a[4]), old2 = rd(a[5]);
        Smk.Image im = Smk.parse(neu);
        ck(im.product.equals("SMK-37 Pro_909") && im.end == Smk.C3_END && !im.stock, "JIANT FM: Pro, with its VM part");
        ck(Smk.parse(old).product.equals("SMK-37 Pro_900") && Smk.parse(old).end == Smk.APP_END, "JIANT v0.9.18: Pro_900");
        byte[] dev = device(old), was = dev.clone();
        Sim s = new Sim(dev); s.stallFirst = 1;
        JlUboot u = up(s, ld);
        ck(u.chipKey == 0x980F && u.flashId == 0x856014 && JlUboot.knownFlash(u.flashId) && JlUboot.knownFlash(0xEB6014) && !JlUboot.knownFlash(0xEF4015), "the loader in RAM, chip key 980F, flash 856014 (after a stalled first command)");
        byte[] c1 = u.dump((x, y) -> {}), c2 = u.dump((x, y) -> {});
        ck(Arrays.equals(c1, was) && Arrays.equals(c1, c2) && s.erases == 0 && s.writes == 0, "the copy: 1 MB, twice the same, nothing written");
        ck("SMK-37 Pro_900".equals(Smk.installed(c1)) && Smk.check(c1).equals("SMK-37 Pro"), "it knows the firmware installed and the model");
        Smk.fits(im, c1);
        int n = Smk.install(u, im, c1, (x, y) -> {});
        boolean ok = n > 100;
        for (int i = 0; i < 0x100000; i++) ok &= i >= 0x4000 && i < Smk.C3_END ? dev[i] == im.flash[i] : dev[i] == was[i];
        ck(ok, "v0.9.18 -> JIANT FM: " + n + " sectors; the boot head, pairing, calibration, key map and resources untouched");
        u.run(); ck(s.ran, "and it leaves the boot mode");
        Smk.Image back = Smk.ofBackup(c1);
        ck(Smk.install(up(new Sim(dev), ld), back, dev.clone(), (x, y) -> {}) > 0 && Arrays.equals(dev, was), "the copy put back: every byte as it was");
        ck(Smk.install(up(new Sim(dev), ld), back, dev.clone(), (x, y) -> {}) == 0, "the same again: nothing to write");
        Smk.Image mi = Smk.parse(midi);
        dev = device(neu); s = new Sim(dev);
        ck("SMK-37 Pro_909".equals(Smk.installed(dev)) && Smk.install(up(s, ld), mi, dev.clone(), (x, y) -> {}) < 200 && Arrays.equals(Arrays.copyOfRange(dev, 0x4000, Smk.C3_END), Arrays.copyOfRange(mi.flash, 0x4000, Smk.C3_END)), "JIANT FM -> its MIDI build");

        ok = true;                                           // cut anywhere: no firmware that looks whole, then finished
        for (int cut : new int[]{0, 1, 7, 8, 300, 900, 1100, 1300}) {
            dev = was.clone(); s = new Sim(dev); s.cut = cut;
            JlUboot v = up(s, ld);
            String e = refused(() -> Smk.install(v, im, was, (x, y) -> {}));
            if (cut > 0) ok &= e == null || (!Smk.areaOk(dev) && Smk.same(dev, was));
            Sim t = new Sim(dev);
            Smk.install(up(t, ld), im, dev.clone(), (x, y) -> {});
            ok &= Arrays.equals(Arrays.copyOfRange(dev, 0x4000, Smk.C3_END), Arrays.copyOfRange(im.flash, 0x4000, Smk.C3_END)) && Smk.same(dev, was);
        }
        ck(ok, "the cable out at any point: no half firmware that looks whole; taken up again and finished");
        dev = was.clone(); s = new Sim(dev); u = up(s, ld);
        byte[] g1 = u.dump((x, y) -> {}); s.badReads = 1;
        ck(!Arrays.equals(g1, u.dump((x, y) -> {})), "a bad read: the two copies differ");
        u = up(new Sim(was.clone()), ld);
        for (int w : new int[]{0, 0x3000, 0xAD000, 0xBF000, 0xC0000, 0xC1000, 0xC2000, 0xF4000, 0xFF000, 0x4100, -4096}) {
            final int at = w; final JlUboot v = u;
            ck(refused(() -> v.erase(at)) != null && refused(() -> v.write(at, new byte[0x100000])) != null, String.format("a write at %X refused", w));
        }
        ck(refused(() -> Smk.fits(Smk.parse(elite), was)) != null, "an Elite firmware on a Pro refused");
        ck(Smk.check(device(old2)).equals("SMK-37 Elite"), "an Elite known as one");
        ck(refused(() -> Smk.check(new byte[0x100000])) != null, "an empty copy refused");
        byte[] x = was.clone(); x[0x4005] ^= 1; ck(refused(() -> Smk.check(x)) != null, "an unknown app area refused");
        byte[] y = was.clone(); for (int o = 32; o < 0x400; o++) y[o] ^= 1; ck(refused(() -> Smk.check(y)) != null, "an unknown boot head refused");
        byte[] z = neu.clone(); z[400000] ^= 1; ck(refused(() -> Smk.parse(z)) != null, "a damaged package refused");
        ck(refused(() -> Smk.parse(Arrays.copyOf(neu, 300000))) != null && refused(() -> Smk.parse(new byte[9000])) != null, "a short file, a blank one refused");
        if (a.length > 6 && !a[6].equals("-")) ck(refused(() -> Smk.parse(rd(a[6]))) != null, "an FM-1 package refused");
        if (a.length > 8) {                                  // (0.3) JIANT BYTE: its flash.bin to 0x9D000 (no VM part)
            Smk.Image bi = Smk.parse(rd(a[7])), bm = Smk.parse(rd(a[8]));
            ck(bi.product.equals("SMK-37 Pro_919") && bi.end == Smk.APP_END && bm.product.equals("SMK-37 Pro_919"), "JIANT BYTE: Pro_919, the app area alone");
            byte[] fd = device(neu), fw = fd.clone(); Sim bs = new Sim(fd);
            Smk.fits(bi, fw);
            int bn = Smk.install(up(bs, ld), bi, fw, (p, q) -> {});
            boolean bo = bn > 100;
            for (int i = 0; i < 0x100000; i++) bo &= i >= 0x4000 && i < Smk.APP_END ? fd[i] == bi.flash[i] : fd[i] == fw[i];
            ck(bo, "JIANT FM -> JIANT BYTE: " + bn + " sectors, only the app area (0x9D000 on as it was)");
            ck("SMK-37 Pro_919".equals(Smk.installed(fd)) && Smk.check(fd).equals("SMK-37 Pro"), "then it knows JIANT BYTE installed");
            ck(Smk.install(up(new Sim(fd), ld), bm, fd.clone(), (p, q) -> {}) > 0 && Arrays.equals(Arrays.copyOfRange(fd, 0x4000, Smk.APP_END), Arrays.copyOfRange(bm.flash, 0x4000, Smk.APP_END)), "JIANT BYTE -> its MIDI build");
            ck(Smk.install(up(new Sim(fd), ld), im, fd.clone(), (p, q) -> {}) > 0 && Arrays.equals(Arrays.copyOfRange(fd, 0x4000, Smk.C3_END), Arrays.copyOfRange(im.flash, 0x4000, Smk.C3_END)), "JIANT BYTE -> JIANT FM again, its VM part too");
        }
        Smk.Image st = Smk.parse(old); st.stock = true;      // (M-VAVE's own is not in the repo: its boot head rule, on ours)
        ck(refused(() -> Smk.fits(st, was)) == null, "an official one whose boot head is the keyboard's: taken");
        byte[] h = was.clone(); h[0x2000] ^= 1; ck(refused(() -> Smk.fits(st, h)) != null, "another boot head: refused");
        byte[] r = was.clone(); r[0xBFF06] = 0x41; r[0xBFF07] = 0x54; int c = JlUboot.crc16(r, 0xBFF02, 78, 0); r[0xBFF00] = (byte) c; r[0xBFF01] = (byte) (c >> 8);
        ck(refused(() -> Smk.check(r)) != null, "an update half way on the device: refused");
        System.out.println(fails == 0 ? "SMK RESCUE TESTS PASSED" : fails + " FAILED");
        System.exit(fails == 0 ? 0 : 1);
    }
}

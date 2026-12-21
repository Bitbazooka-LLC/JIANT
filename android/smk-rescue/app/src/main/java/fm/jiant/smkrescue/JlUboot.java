// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
// JieLi WL82 UBOOT1.00 / LoaderV2 over USB Bulk-Only Transport, straight from the phone: rescue/firmware/src/jieli_uboot.c
// and pio_host.c in Java (after kagaimiq's jl-uboot-tool). The loader (wl82loader.bin) runs in RAM. Writes: whole 4 KiB
// sectors inside [WRITE_MIN, WRITE_END) only, refused here whatever the caller asks: never the boot head (0..0x3FFF), the
// update records' sector, the Bluetooth pairing, the factory calibration, the key map or the stock resources (0xAD000..).
// No Android classes: test/ runs it against a simulated SMK-37.
package fm.jiant.smkrescue;

import java.io.IOException;
import java.util.Arrays;

final class JlUboot {
    static final int SECTOR = 0x1000, IO = 512, FLASH = 0x100000, WRITE_MIN = 0x4000, WRITE_END = 0xAD000;
    static final int LOADER_LEN = 24064;
    static final String LOADER_SHA = "d41da6126760c9d66660bcc0cac8d27d221806c5e369a8036921efe68dca5376";
    static final int CHIP_KEY = 0x980F;
    /** the 1 MiB parts known: EB6014 (genkigenki's SMK-37), 856014 (the owner's SMK-37 Pro, 2026-12-21, and the first FM-1s),
     *  B36014 (the later FM-1s); all of 4 KiB sectors */
    static boolean knownFlash(int id) { id &= 0xFFFFFF; return id == 0xEB6014 || id == 0x856014 || id == 0xB36014; }
    private static final int LOADER_ADDR = 0x1C02000, T = 5000;

    interface Usb {
        int out(byte[] b, int len, int ms);
        int in(byte[] b, int len, int ms);
        void clearHalts();
    }
    interface Progress { void at(int done, int total); }

    private final Usb usb;
    private int tag = 1, chunk = IO;
    private boolean loader;
    int chipKey, flashId;

    JlUboot(Usb usb) { this.usb = usb; }

    static int crc16(byte[] d, int off, int len, int c) {
        for (int i = off; i < off + len; i++) {
            c ^= (d[i] & 0xFF) << 8;
            for (int k = 0; k < 8; k++) c = (c & 0x8000) != 0 ? ((c << 1) ^ 0x1021) & 0xFFFF : (c << 1) & 0xFFFF;
        }
        return c;
    }
    private static void be32(byte[] p, int o, int v) {
        p[o] = (byte) (v >> 24); p[o + 1] = (byte) (v >> 16); p[o + 2] = (byte) (v >> 8); p[o + 3] = (byte) v;
    }
    private static void le32(byte[] p, int o, int v) {
        p[o] = (byte) v; p[o + 1] = (byte) (v >> 8); p[o + 2] = (byte) (v >> 16); p[o + 3] = (byte) (v >> 24);
    }

    private void bot(byte[] cdb, boolean in, byte[] data, int len) throws IOException {
        byte[] w = new byte[31], s = new byte[13];
        int t = tag++;
        le32(w, 0, 0x43425355); le32(w, 4, t); le32(w, 8, len);
        w[12] = (byte) (in ? 0x80 : 0); w[14] = (byte) cdb.length;
        System.arraycopy(cdb, 0, w, 15, cdb.length);
        String what = String.format("%02X%02X", cdb[0], cdb[1]);
        if (usb.out(w, 31, T) != 31) throw new IOException("USB: el teclado no tomó el comando " + what);
        if (len > 0) {
            int n = in ? usb.in(data, len, T) : usb.out(data, len, T);
            if (n != len) throw new IOException("USB: comando " + what + ", " + n + " de " + len + " bytes");
        }
        if (usb.in(s, 13, T) != 13) throw new IOException("USB: sin respuesta final al comando " + what);
        byte[] e = new byte[8];
        le32(e, 0, 0x53425355); le32(e, 4, t);
        for (int i = 0; i < 8; i++) if (s[i] != e[i]) throw new IOException("USB: respuesta de otro comando (" + what + ")");
        if (s[12] != 0) throw new IOException("El teclado rechazó el comando " + what + " (" + s[12] + ")");
    }
    private static byte[] cdb(int cmd, byte[] args) {
        byte[] c = new byte[16];
        Arrays.fill(c, (byte) 0xFF);
        c[0] = (byte) (cmd >> 8); c[1] = (byte) cmd;
        System.arraycopy(args, 0, c, 2, args.length);
        return c;
    }
    private byte[] exec(int cmd, byte... args) throws IOException {
        byte[] r = new byte[16];
        bot(cdb(cmd, args), true, r, 16);
        if ((r[0] & 0xFF) != cmd >> 8 || (r[1] & 0xFF) != (cmd & 0xFF))
            throw new IOException(String.format("Comando %04X contestado como %02X%02X", cmd, r[0], r[1]));
        return r;
    }
    private void block(int cmd, int addr, byte[] d, int off) throws IOException {    // 512 bytes, their CRC in the command
        byte[] a = new byte[9], b = Arrays.copyOfRange(d, off, off + IO);
        int c = crc16(b, 0, IO, 0);
        be32(a, 0, addr);
        a[4] = (byte) (IO >> 8); a[5] = (byte) IO; a[6] = 0; a[7] = (byte) c; a[8] = (byte) (c >> 8);
        bot(cdb(cmd, a), false, b, IO);
    }

    /** INQUIRY: the boot mode answers. (Android's own storage driver may have left a transfer half done: cleared, again) */
    String inquiry() throws IOException {
        IOException last = null;
        for (int k = 0; k < 3; k++) {
            try {
                byte[] r = new byte[36];
                bot(new byte[]{0x12, 0, 0, 0, 36, 0}, true, r, 36);
                StringBuilder s = new StringBuilder();
                for (int i = 8; i < 36; i++) s.append(r[i] >= 32 && r[i] < 127 ? (char) r[i] : ' ');
                return s.toString().trim().replaceAll(" +", " ");
            } catch (IOException e) { last = e; usb.clearHalts(); }
        }
        throw last;
    }

    /** The loader into RAM and run (nothing in the flash changes), then the chip's key and the flash's id. */
    void start(byte[] blob) throws IOException {
        if (blob.length != LOADER_LEN) throw new IOException("wl82loader.bin dañado");
        byte[] a = new byte[6];
        for (int o = 0; o < LOADER_LEN; o += IO) block(0xFB06, LOADER_ADDR + o, blob, o);
        be32(a, 0, LOADER_ADDR); a[4] = 0; a[5] = 1;
        exec(0xFB08, a);
        loader = true;
        try {
            byte[] r = exec(0xFC14);
            long n = (r[2] & 0xFFL) << 24 | (r[3] & 0xFF) << 16 | (r[4] & 0xFF) << 8 | (r[5] & 0xFF);
            chunk = (int) Math.max(IO, Math.min(n, 4096) / IO * IO);
        } catch (IOException e) { usb.clearHalts(); }                                // (not every loader has it: 512)
        byte[] r = exec(0xFC09, (byte) 0, (byte) 0xAC, (byte) 0x69, (byte) 0);
        byte[] k = {r[7], r[6]};
        cipher(k);
        chipKey = (k[0] & 0xFF) | (k[1] & 0xFF) << 8;
        keepalive();
    }
    /** (the loader resets the chip after ~3 s without a command: it starts whatever is in its flash) */
    void keepalive() throws IOException {
        byte[] r = exec(0xFC0A);
        flashId = (r[4] & 0xFF) | (r[5] & 0xFF) << 8 | (r[6] & 0xFF) << 16 | (r[7] & 0xFF) << 24;
    }
    static void cipher(byte[] b) {
        int[] m = {0xC3, 0xCF, 0xC0, 0xE8, 0xCE, 0xD2, 0xB0, 0xAE, 0xC4, 0xE3, 0xA3, 0xAC, 0xD3, 0xF1, 0xC1, 0xD6};
        int c = crc16(new byte[]{-1, -1}, 0, 2, 0xFFFF);
        for (int i = 0; i < b.length; i++) { c = crc16(new byte[]{(byte) m[i % 16]}, 0, 1, c); b[i] ^= (byte) c; }
    }

    void read(int addr, byte[] to, int off, int len) throws IOException {
        if (!loader || addr < 0 || addr + len > FLASH) throw new IOException("lectura fuera de la memoria");
        for (int i = 0; i < len; ) {
            int n = Math.min(chunk, len - i);
            byte[] a = new byte[6], b = new byte[n];
            be32(a, 0, addr + i); a[4] = (byte) (n >> 8); a[5] = (byte) n;
            bot(cdb(0xFD05, a), true, b, n);
            System.arraycopy(b, 0, to, off + i, n);
            i += n;
        }
    }
    byte[] dump(Progress p) throws IOException {
        byte[] d = new byte[FLASH];
        for (int a = 0; a < FLASH; a += SECTOR) { read(a, d, a, SECTOR); p.at(a + SECTOR, FLASH); }
        return d;
    }
    private static void writable(int a) throws IOException {
        if (a < WRITE_MIN || a >= WRITE_END || a % SECTOR != 0)
            throw new IOException(String.format("escritura en %05X prohibida", a));
    }
    void erase(int addr) throws IOException {
        writable(addr);
        if (!loader) throw new IOException("sin loader");
        byte[] a = new byte[4];
        be32(a, 0, addr);
        exec(0xFB01, a);
    }
    /** One sector: erased, written and read back (a second try if it reads back otherwise). */
    void write(int addr, byte[] img) throws IOException {
        writable(addr);
        byte[] b = new byte[SECTOR];
        for (int t = 0; t < 2; t++) {
            erase(addr);
            for (int o = SECTOR - IO; o >= 0; o -= IO) block(0xFB04, addr + o, img, addr + o);   // (its first bytes last)
            read(addr, b, 0, SECTOR);
            if (Arrays.equals(b, Arrays.copyOfRange(img, addr, addr + SECTOR))) return;
        }
        throw new IOException(String.format("El sector %05X no quedó bien escrito", addr));
    }
    /** Out of the boot mode into the firmware (the chip may leave before it answers). */
    void run() {
        try { exec(0xFC0C, (byte) 0, (byte) 0, (byte) 0, (byte) 1); } catch (IOException e) { /* (gone) */ }
        loader = false;
    }
}

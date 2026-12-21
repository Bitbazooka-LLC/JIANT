// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
// What an SMK-37's flash holds and what may be written there: the .fwsc packages (JIANT's and M-VAVE's own, the latter
// read as web/studio/smk37/smkstock.js does: after genkigenki, GPL-3.0), the checks on the device's flash, and the write,
// after firmware/loader/ldr_core.c (the same area, the same checks). docs/SMK37.md has the map. No Android classes.
package fm.jiant.smkrescue;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

final class Smk {
    static final int HEAD = 0x4000, APP_END = 0x9D000, C3_END = 0xAD000, RT = 0x4060, RT_LEN = 0xC0;

    static final class Refused extends Exception { Refused(String m) { super(m); } }

    static final class Image {
        String product, model;      // "SMK-37 Pro_909", "SMK-37 Pro"
        boolean stock, backup;
        byte[] flash;               // [0, end): what goes at each address (from HEAD up)
        int end;                    // APP_END, or C3_END with the second segment's VM part (a copy: too)
    }

    static String sha(byte[] d, int off, int len) {
        try {
            MessageDigest m = MessageDigest.getInstance("SHA-256");
            m.update(d, off, len);
            StringBuilder s = new StringBuilder();
            for (byte b : m.digest()) s.append(String.format("%02x", b & 0xFF));
            return s.toString();
        } catch (Exception e) { throw new IllegalStateException(e); }
    }
    private static int u16(byte[] p, int o) { return (p[o] & 0xFF) | (p[o + 1] & 0xFF) << 8; }
    private static int u32(byte[] p, int o) { return u16(p, o) | u16(p, o + 2) << 16; }
    private static byte[] enc(byte[] s, int off, int len) {              // JieLi's header cipher (its own inverse)
        byte[] o = Arrays.copyOfRange(s, off, off + len);
        for (int i = 0, k = 0xFFFF; i < len; i++) { o[i] ^= (byte) k; k = ((k << 1) ^ ((k & 0x8000) != 0 ? 0x1021 : 0)) & 0xFFFF; }
        return o;
    }
    static void sfc(byte[] p, int off, int len, int key) {               // the app area's: per 32 bytes, key ^ offset / 4
        for (int i = 0; i < len; i += 32)
            for (int j = 0, k = key ^ (i >> 2); j < 32 && i + j < len; j++) {
                p[off + i + j] ^= (byte) k;
                k = ((k << 1) ^ ((k & 0x8000) != 0 ? 0x1021 : 0)) & 0xFFFF;
            }
    }

    // ---- packages ----
    private static final int BLK = 0x30, KEEP = 0x2F;
    private static boolean mark(byte[] f, int n) { int c = ((f[n * BLK + KEEP] & 0xFF) - n - 1) & 0xFF; return c >= 0x20 && c < 0x7F; }
    private static boolean unused(byte[] f, int n) { return f[n * BLK + KEEP] == 0x7D; }
    private static byte[] plain(byte[] f, int blocks) {
        byte[] o = new byte[f.length - blocks];
        for (int i = 0; i < blocks; i++) System.arraycopy(f, i * BLK, o, i * KEEP, KEEP);
        System.arraycopy(f, blocks * BLK, o, blocks * KEEP, f.length - blocks * BLK);
        return o;
    }
    /** {offset, length} of the entry of this type, its CRC16 checked; null: none */
    private static int[] entry(byte[] img, int type) throws Refused {
        if (img.length < 0x400) throw new Refused("El archivo es demasiado corto.");
        byte[] h = enc(img, 0, 0x40);
        int n = u16(h, 8);
        if (JlUboot.crc16(h, 2, 0x3E, 0) != u16(h, 0) || n < 1 || n > 11 || JlUboot.crc16(img, 0x40, n * 0x50, 0) != u16(h, 2))
            throw new Refused("El archivo no es un firmware .fwsc o está dañado.");
        for (int i = 0; i < n; i++) {
            byte[] e = enc(img, 0x40 + i * 0x50, 0x50);
            if (u16(e, 0) != type) continue;
            long o = u32(e, 8) & 0xFFFFFFFFL, l = u32(e, 12) & 0xFFFFFFFFL;
            if (o + l > img.length || JlUboot.crc16(img, (int) o, (int) l, 0) != u16(e, 4)) throw new Refused("El archivo está dañado (CRC).");
            return new int[]{(int) o, (int) l};
        }
        return null;
    }
    static Image parse(byte[] f) throws Refused {
        if (f.length < 64 * BLK) throw new Refused("El archivo es demasiado corto.");
        int id = 20, all;
        while (id < 64 && !unused(f, id) && mark(f, id)) id++;
        if (id == 20 || id >= 64 || !unused(f, id)) id = 20;
        for (all = id; all < 64 && unused(f, all); all++) ;
        byte[] img = null;
        Refused why = null;
        for (int n : new int[]{all, 20}) {
            try { byte[] p = plain(f, n); if (entry(p, 0) != null) { img = p; id = Math.min(id, n); break; } }
            catch (Refused e) { why = e; }
        }
        if (img == null) throw why != null ? why : new Refused("El archivo no trae un firmware.");
        StringBuilder s = new StringBuilder();
        for (int i = 0; i < id; i++) if (!unused(f, i)) s.append((char) (((f[i * BLK + KEEP] & 0xFF) - i - 1) & 0xFF));
        Image r = new Image();
        r.product = s.toString();
        Matcher m = Pattern.compile("(?i)SMK-37 (Pro|Elite)_(\\d{3})").matcher(r.product);
        if (!m.matches()) throw new Refused("Este firmware no es para el SMK-37 (es para " + r.product + ").");
        r.model = m.group(1).equalsIgnoreCase("Pro") ? "SMK-37 Pro" : "SMK-37 Elite";
        r.stock = m.group(2).startsWith("0");
        int[] fl = entry(img, 0), c3 = entry(img, 202);
        if (fl[1] < APP_END || fl[1] > JlUboot.FLASH) throw new Refused("El firmware no tiene la forma de uno del SMK-37.");
        if (!r.stock && fl[1] != APP_END) throw new Refused("Paquete de la comunidad con otra forma: no lo escribo.");
        if (entry(img, 200) != null || entry(img, 201) != null) throw new Refused("Es un paquete del FM-1, no del SMK-37.");
        if (c3 != null && (r.stock || c3[1] < 1 || c3[1] > C3_END - APP_END)) throw new Refused("Segundo segmento con otra forma.");
        r.end = c3 != null ? C3_END : APP_END;
        r.flash = new byte[r.end];
        Arrays.fill(r.flash, (byte) 0xFF);
        System.arraycopy(img, fl[0], r.flash, 0, APP_END);
        if (c3 != null) System.arraycopy(img, c3[0], r.flash, APP_END, c3[1]);
        if (!areaOk(r.flash)) throw new Refused("El firmware no es para este chip.");
        return r;
    }
    /** a copy made by this app, to put back */
    static Image ofBackup(byte[] d) throws Refused {
        Image r = new Image();
        r.model = check(d);
        r.product = "la copia guardada (" + installed(d) + ")";
        r.backup = true;
        r.end = C3_END;
        r.flash = Arrays.copyOf(d, C3_END);
        return r;
    }

    // ---- the device's flash ----
    static boolean areaOk(byte[] d) {                                    // the app area's first entry deciphers with the chip's key
        byte[] e = Arrays.copyOfRange(d, HEAD, HEAD + 32);
        sfc(e, 0, 32, JlUboot.CHIP_KEY);
        return JlUboot.crc16(e, 2, 30, 0) == u16(e, 0);
    }
    static boolean headOk(byte[] d) {                                    // the boot head: isd_config.ini there and whole
        for (int o = 32; o < 0x400; o += 32) {
            byte[] e = enc(d, o, 32);
            if (JlUboot.crc16(e, 2, 30, 0) != u16(e, 0)) return false;
            if (new String(e, 16, 14, StandardCharsets.ISO_8859_1).equals("isd_config.ini")) {
                int a = u32(e, 4);
                if (a < 0 || a + 34 > HEAD || JlUboot.crc16(d, a, 32, 0) != u16(d, a + 32)) return false;
                int sum = 0, k = 0;                                      // (the key kept there: ldr_core.c ldr_chip_key)
                for (int i = 0; i < 16; i++) sum += d[a + i] & 0xFF;
                sum &= 0xFF;
                sum = sum >= 0xE0 ? 0xAA : sum <= 0x10 ? 0x55 : sum;
                for (int i = 0; i < 16; i++) if (((d[a + 16 + i] ^ d[a + 15 - i]) & 0xFF) < sum) k |= 1 << i;
                return k == JlUboot.CHIP_KEY;
            }
            if (u16(e, 14) != 0) return false;
        }
        return false;
    }
    /** "SMK-37 Pro_900": the firmware's own name in the app area; null: none found */
    static String installed(byte[] d) {
        byte[] p = Arrays.copyOfRange(d, HEAD, APP_END);
        sfc(p, 0, p.length, JlUboot.CHIP_KEY);
        String s = new String(p, StandardCharsets.ISO_8859_1), any = null;
        Matcher m = Pattern.compile("(?i)(ota-)?SMK-37 (Pro|Elite)(_\\d{3})?").matcher(s);
        while (m.find()) if (m.group(1) == null) { if (m.group(3) != null) return m.group(); any = m.group(); }
        return any;
    }
    /** the flash read from the device is an SMK-37's, whole: its model; else why not */
    static String check(byte[] d) throws Refused {
        if (d.length != JlUboot.FLASH) throw new Refused("La copia no tiene 1 MB.");
        if (!headOk(d)) throw new Refused("El sector de arranque no es el esperado: no escribo nada.");
        if (!areaOk(d)) throw new Refused("El firmware instalado no se puede reconocer: no escribo nada.");
        String i = installed(d);
        if (i == null) throw new Refused("No pude reconocer si es Pro o Élite: no escribo nada.");
        for (int s = 0x9E000; s <= 0xC0000; s += 0x1000) {               // an update half way: the SPL would take it up
            int r = s - 0x100;
            if (u16(d, r + 6) == 0x5441 && u16(d, r) != 0 && u16(d, r) == JlUboot.crc16(d, r + 2, 78, 0))
                throw new Refused("Hay una actualización a medio hacer en el teclado: no escribo nada.");
        }
        return i.toLowerCase().contains("elite") ? "SMK-37 Elite" : "SMK-37 Pro";
    }
    /** may this image go on this device (its flash as in the copy)? */
    static void fits(Image im, byte[] copy) throws Refused {
        String model = check(copy);
        if (!im.model.equals(model)) throw new Refused("El firmware es para " + im.model + " y el teclado es " + model + ".");
        if (!Arrays.equals(Arrays.copyOfRange(im.flash, RT, RT + RT_LEN), Arrays.copyOfRange(copy, RT, RT + RT_LEN)))
            throw new Refused("El mapa de memoria del firmware no es el del teclado: no escribo nada.");
        if (im.stock && !Arrays.equals(Arrays.copyOf(im.flash, HEAD), Arrays.copyOf(copy, HEAD)))
            throw new Refused("El arranque del teclado no es el de este firmware oficial (¿V015 en vez de V016?): no escribo nada.");
    }
    /** the parts nothing here ever writes, as in the copy: the same keyboard, untouched */
    static boolean same(byte[] now, byte[] copy) {
        return now.length == copy.length && Arrays.equals(Arrays.copyOf(now, HEAD), Arrays.copyOf(copy, HEAD))
                && Arrays.equals(Arrays.copyOfRange(now, 0xC0000, 0x100000), Arrays.copyOfRange(copy, 0xC0000, 0x100000));
    }

    /**
     * The image into the device: only the sectors that differ. The app area's first sector (its header) is erased first
     * and written last, so a write cut half way leaves no firmware that looks whole; every sector read back as written,
     * then all of it once more. The number of sectors written.
     */
    static int install(JlUboot u, Image im, byte[] now, JlUboot.Progress p) throws IOException {
        List<Integer> todo = new ArrayList<>();
        for (int a = HEAD; a < im.end; a += JlUboot.SECTOR)
            if (!Arrays.equals(Arrays.copyOfRange(im.flash, a, a + JlUboot.SECTOR), Arrays.copyOfRange(now, a, a + JlUboot.SECTOR))) todo.add(a);
        if (todo.isEmpty()) return 0;
        todo.remove((Integer) HEAD);
        int n = 0, total = todo.size() + 1;
        u.erase(HEAD);
        for (int a : todo) { u.write(a, im.flash); p.at(++n, total); }
        u.write(HEAD, im.flash);
        p.at(total, total);
        byte[] b = new byte[im.end];
        for (int a = HEAD; a < im.end; a += JlUboot.SECTOR) u.read(a, b, a, JlUboot.SECTOR);
        if (!Arrays.equals(Arrays.copyOfRange(b, HEAD, im.end), Arrays.copyOfRange(im.flash, HEAD, im.end)))
            throw new IOException("La comprobación final no coincide");
        return total;
    }
}

// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
// JIANT SMK Rescue: an SMK-37 in the chip's boot mode (OCTAVE - and + held 5 s with JIANT running), on the phone's OTG cable.
// 1 READ: the loader in RAM, the whole flash twice (nothing written), checked, the copy kept in the phone.
// 2 WRITE: only after a copy, of the firmware picked: JIANT FM or (0.3) JIANT BYTE (inside the app), M-VAVE's own .fwsc, or the copy back.
package fm.jiant.smkrescue;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.PendingIntent;
import android.content.BroadcastReceiver;
import android.content.ContentValues;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.hardware.usb.*;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.MediaStore;
import android.view.Gravity;
import android.view.WindowManager;
import android.widget.*;

import java.io.*;
import java.text.SimpleDateFormat;
import java.util.*;
import java.util.concurrent.*;

public class MainActivity extends Activity {
    private static final String PERM = "fm.jiant.smkrescue.USB";
    private static final int BG = 0xFF07050B, INK = 0xFFF6F2EC, DIM = 0xFFA79FB4, VIO = 0xFFB870FF, ORA = 0xFFFF8A2A, YEL = 0xFFFFC93A,
            RED = 0xFFFF4B4B, CARD = 0xFF15101D;
    private final ScheduledExecutorService work = Executors.newSingleThreadScheduledExecutor();
    private UsbManager usb;
    private UsbDeviceConnection conn;       // (work's)
    private UsbInterface itf;
    private JlUboot boot;
    private byte[] now;                     // the flash as read in this session
    private byte[] copy;                    // the copy that goes with this keyboard
    private volatile boolean busy, hold;   // hold: a result on the screen, kept until its button
    private boolean asked;
    private TextView title, help, logv;
    private ProgressBar bar;
    private LinearLayout acts;
    private final StringBuilder log = new StringBuilder();

    private final BroadcastReceiver rx = new BroadcastReceiver() {
        @Override public void onReceive(Context c, Intent i) { asked = false; look(); }
    };

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        usb = (UsbManager) getSystemService(USB_SERVICE);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().setStatusBarColor(BG);
        getWindow().setNavigationBarColor(BG);
        LinearLayout v = new LinearLayout(this);
        v.setOrientation(LinearLayout.VERTICAL);
        v.setPadding(dp(20), dp(24), dp(20), dp(24));
        v.addView(text("JIANT · SMK-37", 14, VIO, true));
        v.addView(text("Recuperación", 30, INK, true));
        title = text("", 20, YEL, true); title.setPadding(0, dp(18), 0, dp(6)); v.addView(title);
        help = text("", 16, INK, false); help.setLineSpacing(0, 1.2f); v.addView(help);
        bar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        bar.setMax(1000); bar.setVisibility(ProgressBar.GONE); bar.setPadding(0, dp(14), 0, dp(6)); v.addView(bar);
        acts = new LinearLayout(this); acts.setOrientation(LinearLayout.VERTICAL); acts.setPadding(0, dp(10), 0, 0); v.addView(acts);
        TextView share = text("Compartir el registro", 15, ORA, true);
        share.setPadding(0, dp(24), 0, dp(10)); share.setMinHeight(dp(48)); share.setOnClickListener(x -> share()); v.addView(share);
        logv = text("", 12, DIM, false); logv.setTypeface(Typeface.MONOSPACE); logv.setTextIsSelectable(true); v.addView(logv);
        ScrollView sc = new ScrollView(this);
        sc.setBackgroundColor(BG); sc.setFitsSystemWindows(true); sc.addView(v);
        setContentView(sc);
        IntentFilter f = new IntentFilter(PERM);
        f.addAction(UsbManager.ACTION_USB_DEVICE_DETACHED);
        if (Build.VERSION.SDK_INT >= 33) registerReceiver(rx, f, RECEIVER_EXPORTED); else registerReceiver(rx, f);
        say("App " + version() + " · Android " + Build.VERSION.RELEASE + " · " + Build.MANUFACTURER + " " + Build.MODEL);
        work.scheduleWithFixedDelay(this::beat, 900, 900, TimeUnit.MILLISECONDS);
        idle();
    }
    @Override protected void onNewIntent(Intent i) { super.onNewIntent(i); asked = false; hold = false; look(); }
    @Override protected void onResume() { super.onResume(); look(); }
    @Override protected void onDestroy() { unregisterReceiver(rx); work.execute(this::close); work.shutdown(); super.onDestroy(); }
    @Override public void onBackPressed() {
        if (busy) Toast.makeText(this, "Esperá: está trabajando con el teclado", Toast.LENGTH_LONG).show(); else super.onBackPressed();
    }

    // ---- the screen ----
    private int dp(int v) { return Math.round(v * getResources().getDisplayMetrics().density); }
    private String version() { try { return getPackageManager().getPackageInfo(getPackageName(), 0).versionName; } catch (Exception e) { return "?"; } }
    private TextView text(String s, int sp, int col, boolean bold) {
        TextView t = new TextView(this);
        t.setText(s); t.setTextSize(sp); t.setTextColor(col);
        if (bold) t.setTypeface(Typeface.DEFAULT_BOLD);
        return t;
    }
    private void button(String s, int col, Runnable r) {
        Button b = new Button(this);
        b.setText(s); b.setAllCaps(false); b.setTextSize(17); b.setTextColor(col == CARD ? INK : Color.BLACK); b.setMinHeight(dp(56));
        b.setPadding(dp(16), dp(10), dp(16), dp(10)); b.setGravity(Gravity.CENTER);
        GradientDrawable g = new GradientDrawable();
        g.setColor(col); g.setCornerRadius(dp(8)); if (col == CARD) g.setStroke(dp(1), 0xFF4A3A60);
        b.setBackground(g);
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(-1, -2);
        p.topMargin = dp(10); b.setLayoutParams(p);
        b.setOnClickListener(x -> { if (!busy) r.run(); });
        acts.addView(b);
    }
    private void show(String t, String h, int col) {
        runOnUiThread(() -> { title.setText(t); title.setTextColor(col); help.setText(h); acts.removeAllViews(); bar.setVisibility(ProgressBar.GONE); });
    }
    private void step(int done, int total) { runOnUiThread(() -> { bar.setVisibility(ProgressBar.VISIBLE); bar.setProgress((int) (1000L * done / total)); }); }
    private void say(String s) {
        String l = new SimpleDateFormat("HH:mm:ss", Locale.US).format(new Date()) + "  " + s + "\n";
        synchronized (log) { log.append(l); }
        runOnUiThread(() -> { synchronized (log) { logv.setText(log.toString()); } });
    }
    private void share() {
        String s; synchronized (log) { s = log.toString(); }
        startActivity(Intent.createChooser(new Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT, s), "Compartir el registro"));
    }
    private void idle() {
        show("Conectá el teclado", "1. Prendé el SMK-37 sin tocar nada y esperá la pantalla de JIANT.\n\n2. Conectalo al teléfono con el cable o adaptador OTG.\n\n"
                + "3. Mantené OCTAVE − y OCTAVE + juntos 5 segundos, hasta que diga UBOOT.\n\nLa app lo detecta sola. Tené el teclado con batería cargada.", YEL);
        runOnUiThread(() -> { if (jiant() != null) button("Entrar a UBOOT desde acá", CARD, this::softKey); button("Buscar de nuevo", CARD, () -> { asked = false; look(); }); });
    }

    // ---- USB ----
    private UsbDevice uboot() {
        for (UsbDevice d : usb.getDeviceList().values()) if (d.getVendorId() == 0x4C4A && msc(d) != null) return d;
        return null;
    }
    private UsbDevice jiant() {
        for (UsbDevice d : usb.getDeviceList().values()) if (d.getVendorId() == 0x1209 && d.getProductId() == 1) return d;
        return null;
    }
    private static UsbInterface msc(UsbDevice d) {
        for (int i = 0; i < d.getInterfaceCount(); i++) if (d.getInterface(i).getInterfaceClass() == UsbConstants.USB_CLASS_MASS_STORAGE) return d.getInterface(i);
        return null;
    }
    private boolean allowed(UsbDevice d) {
        if (usb.hasPermission(d)) return true;
        if (!asked) {
            asked = true;
            usb.requestPermission(d, PendingIntent.getBroadcast(this, 0, new Intent(PERM).setPackage(getPackageName()),
                    Build.VERSION.SDK_INT >= 31 ? PendingIntent.FLAG_MUTABLE : 0));
        }
        return false;
    }
    private void look() {                                       // (the UI thread)
        if (busy || hold || boot != null) return;
        UsbDevice d = uboot();
        if (d == null) { if (now == null) idle(); return; }
        if (!allowed(d)) { show("Permití el acceso USB", "Aceptá el aviso de Android para que la app pueda hablar con el teclado.", YEL); return; }
        show("Teclado en modo UBOOT", "Primero lo leo entero y guardo una copia. En este paso no se escribe nada en el teclado. Tarda unos minutos.", YEL);
        button("Leer y guardar la copia", YEL, () -> run(() -> readAll(d)));
    }
    private void softKey() {                                    // F0 22 24 35 7D F7 to its USB-MIDI: the same as the two keys
        UsbDevice d = jiant();
        if (d == null) { idle(); return; }
        if (!allowed(d)) return;
        run(() -> {
            UsbDeviceConnection c = usb.openDevice(d);
            if (c == null) throw new IOException("No pude abrir el teclado");
            try {
                for (int i = 0; i < d.getInterfaceCount(); i++) {
                    UsbInterface f = d.getInterface(i);
                    if (f.getInterfaceClass() != UsbConstants.USB_CLASS_AUDIO || f.getInterfaceSubclass() != 3 || !c.claimInterface(f, true)) continue;
                    for (int e = 0; e < f.getEndpointCount(); e++) if (f.getEndpoint(e).getDirection() == UsbConstants.USB_DIR_OUT) {
                        byte[] k = {0x04, (byte) 0xF0, 0x22, 0x24, 0x07, 0x35, 0x7D, (byte) 0xF7};
                        say("Pedido de UBOOT por USB: " + c.bulkTransfer(f.getEndpoint(e), k, 8, 1000));
                    }
                }
            } finally { c.close(); }
            Thread.sleep(2500);
            runOnUiThread(() -> { asked = false; if (uboot() == null) idle(); });
        });
    }

    private interface Job { void go() throws Exception; }
    private void run(Job j) {
        busy = true;
        work.execute(() -> {
            try { j.go(); }
            catch (Smk.Refused e) { hold = true; say("FRENADO: " + e.getMessage()); close(); show("No escribo nada", e.getMessage() + "\n\nApagá y prendé el teclado: sigue como estaba. Compartime el registro.", RED); }
            catch (Exception e) {
                hold = true;
                say("ERROR: " + (e.getMessage() == null ? e.toString() : e.getMessage())); close();
                show("Se cortó", (e.getMessage() == null ? e.toString() : e.getMessage()) + "\n\n" + (pending().exists()
                        ? "La escritura quedó a medias. No pasa nada: volvé a poner el teclado en UBOOT (si no arranca, apagalo y prendelo conectado) y tocá Leer de nuevo. La copia está guardada."
                        : "No se escribió nada en el teclado. Apagalo, prendelo y probá otra vez."), RED);
            }
            finally { busy = false; runOnUiThread(() -> { if (boot == null && acts.getChildCount() == 0) button("Empezar de nuevo", CARD, () -> { now = null; hold = asked = false; idle(); look(); }); }); if (boot == null) runOnUiThread(this::look2); }
        });
    }
    private void look2() { if (uboot() != null && now == null && acts.getChildCount() == 0) look(); }
    private void beat() {                                       // (the loader resets the chip after 3 s of silence)
        if (boot == null) return;
        try { boot.keepalive(); }
        catch (Exception e) {
            hold = true; say("El teclado se desconectó"); close(); now = null;
            show("El teclado se desconectó", pending().exists() ? "La escritura quedó a medias: volvé a ponerlo en UBOOT y seguí." : "Volvé a ponerlo en UBOOT para seguir.", RED);
            runOnUiThread(() -> button("Empezar de nuevo", CARD, () -> { hold = asked = false; idle(); look(); }));
        }
    }
    private void close() {
        boot = null;
        if (conn != null) { try { conn.releaseInterface(itf); } catch (Exception e) { /* */ } conn.close(); }
        conn = null;
    }
    private void open(UsbDevice d) throws Exception {
        close();
        itf = msc(d);
        UsbEndpoint i = null, o = null;
        for (int k = 0; k < itf.getEndpointCount(); k++) {
            UsbEndpoint e = itf.getEndpoint(k);
            if (e.getType() != UsbConstants.USB_ENDPOINT_XFER_BULK) continue;
            if (e.getDirection() == UsbConstants.USB_DIR_IN) i = e; else o = e;
        }
        conn = usb.openDevice(d);
        if (conn == null || i == null || o == null || !conn.claimInterface(itf, true)) throw new IOException("Android no me deja usar el teclado");
        final UsbDeviceConnection c = conn;
        final UsbEndpoint in = i, out = o;
        JlUboot u = new JlUboot(new JlUboot.Usb() {
            public int out(byte[] b, int n, int ms) { return c.bulkTransfer(out, b, n, ms); }
            public int in(byte[] b, int n, int ms) { return c.bulkTransfer(in, b, n, ms); }
            public void clearHalts() {
                c.controlTransfer(0x02, 1, 0, in.getAddress(), null, 0, 500);
                c.controlTransfer(0x02, 1, 0, out.getAddress(), null, 0, 500);
            }
        });
        say(String.format("USB %04X:%04X %s", d.getVendorId(), d.getProductId(), String.valueOf(d.getProductName())));
        say("Modo boot: " + u.inquiry());
        byte[] l = all(getAssets().open("wl82loader.bin"));
        if (!Smk.sha(l, 0, l.length).equals(JlUboot.LOADER_SHA)) throw new IOException("wl82loader.bin dañado");
        u.start(l);
        say(String.format("Clave del chip %04X · flash %06X", u.chipKey, u.flashId & 0xFFFFFF));
        if (u.chipKey != JlUboot.CHIP_KEY) throw new Smk.Refused("La clave del chip no es la del SMK-37.");
        if (!JlUboot.knownFlash(u.flashId)) throw new Smk.Refused(String.format("La memoria no es la que conozco del SMK-37 (%06X).", u.flashId & 0xFFFFFF));
        boot = u;
    }

    // ---- 1: read ----
    private File store() { return new File(getFilesDir(), "copia.bin"); }
    private File pending() { return new File(getFilesDir(), "a-medias"); }
    private void readAll(UsbDevice d) throws Exception {
        show("Leyendo (1 de 2)", "No desconectes el cable.", YEL);
        open(d);
        byte[] a = boot.dump(this::step);
        show("Leyendo (2 de 2)", "Leo todo otra vez para comparar. No desconectes el cable.", YEL);
        byte[] b = boot.dump(this::step);
        if (!Arrays.equals(a, b)) throw new Smk.Refused("Las dos lecturas no son iguales. Probá con otro cable.");
        say("Copia: " + Smk.sha(a, 0, a.length).substring(0, 16) + " · app " + Smk.sha(a, Smk.HEAD, Smk.APP_END - Smk.HEAD).substring(0, 16)
                + " · arranque " + Smk.sha(a, 0, Smk.HEAD).substring(0, 16));
        say("Instalado: " + Smk.installed(a));
        if (pending().exists() && store().exists()) {           // a write cut half way: this keyboard's copy from before it
            byte[] old = all(new FileInputStream(store()));
            if (!Smk.same(a, old)) throw new Smk.Refused("La copia guardada es de otro teclado.");
            copy = old;
            say("Sigo una escritura que había quedado a medias");
        } else {
            keep(a, String.format("SMK37-copia-%s.bin", new SimpleDateFormat("yyyyMMdd-HHmmss", Locale.US).format(new Date())));
            Smk.check(a);
            put(store(), a);
            copy = a;
        }
        now = a;
        menu();
    }
    private void menu() throws Exception {
        String model = Smk.check(copy), was = Smk.installed(copy);
        String ver = new String(all(getAssets().open("version.txt")), "UTF-8").trim();
        String bver = new String(all(getAssets().open("byte-version.txt")), "UTF-8").trim();   // (0.3)
        String p = model.endsWith("Elite") ? "elite" : "pro";
        show("Copia guardada", "Teclado: " + model + "\nTenía instalado: " + was + "\nLa copia está en Descargas/JIANT-SMK37.\n\n¿Qué le pongo?\n"
                + "Lo que elijas reemplaza el firmware. La calibración de fábrica no se toca.", YEL);
        runOnUiThread(() -> {
            button("JIANT FM " + ver + "\nsinte + modo controlador MIDI", ORA, () -> pick(p));
            button("JIANT FM " + ver + " · MIDI\narranca siempre como controlador", ORA, () -> pick(p + "-MIDI"));
            button("JIANT BYTE " + bver + " (beta)\nsinte + modo controlador MIDI", ORA, () -> pick("byte-" + p));
            button("JIANT BYTE " + bver + " · MIDI (beta)\narranca siempre como controlador", ORA, () -> pick("byte-" + p + "-MIDI"));
            button("Un archivo .fwsc\n(el oficial de M-VAVE u otro)", CARD, () -> startActivityForResult(
                    new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"), 1));
            if (!Arrays.equals(now, copy)) button("Volver a la copia", CARD, () -> run(() -> confirm(Smk.ofBackup(copy))));
            button("Salir sin escribir", CARD, () -> run(() -> { boot.run(); close(); now = null; hold = true; show("Listo", "No se escribió nada. El teclado vuelve a arrancar.", YEL); }));
        });
    }
    private void pick(String n) { run(() -> confirm(Smk.parse(all(getAssets().open("smk37-" + n + ".fwsc"))))); }
    @Override protected void onActivityResult(int rq, int rc, Intent i) {
        if (rq != 1 || rc != RESULT_OK || i == null || i.getData() == null) return;
        Uri u = i.getData();
        run(() -> {
            try { confirm(Smk.parse(all(getContentResolver().openInputStream(u)))); }
            catch (Smk.Refused e) { say("Archivo: " + e.getMessage()); runOnUiThread(() -> Toast.makeText(this, e.getMessage(), Toast.LENGTH_LONG).show()); }
        });
    }

    // ---- 2: write ----
    private void confirm(Smk.Image im) throws Exception {
        if (boot == null || now == null || copy == null) throw new IOException("El teclado ya no está conectado");
        if (!im.backup) Smk.fits(im, copy);
        runOnUiThread(() -> new AlertDialog.Builder(this).setTitle("Escribir " + im.product)
                .setMessage("Se reemplaza el firmware del teclado. Esta app todavía no se probó en un SMK-37 real: si algo sale mal puede quedar sin arrancar hasta repararlo.\n\n"
                        + "Que el teclado tenga batería y no toques el cable. Son unos minutos.")
                .setNegativeButton("Cancelar", null).setPositiveButton("Escribir", (x, y) -> run(() -> write(im))).show());
    }
    private void write(Smk.Image im) throws Exception {
        if (boot == null) throw new IOException("El teclado ya no está conectado");
        show("Escribiendo", im.product + "\n\nNo desconectes el cable ni apagues el teclado.", ORA);
        say("Escribo " + im.product);
        put(pending(), new byte[]{1});
        int n = Smk.install(boot, im, now, this::step);
        if (!pending().delete()) say("(aviso: no pude borrar la marca)");
        say(n + " sectores escritos y comprobados");
        boot.run();
        close();
        now = null;
        hold = true;
        show("Listo", im.product + " quedó escrito y comprobado.\n\nEl teclado arranca solo. Si queda la pantalla negra, apagalo y prendelo.\n\nLa copia de antes sigue en Descargas/JIANT-SMK37.", YEL);
    }

    // ---- files ----
    private static byte[] all(InputStream i) throws IOException {
        try (InputStream s = i) {
            ByteArrayOutputStream o = new ByteArrayOutputStream();
            byte[] b = new byte[65536];
            for (int n; (n = s.read(b)) > 0; ) { o.write(b, 0, n); if (o.size() > 8 << 20) throw new IOException("Archivo demasiado grande"); }
            return o.toByteArray();
        }
    }
    private static void put(File f, byte[] d) throws IOException {
        File t = new File(f.getPath() + ".tmp");
        try (FileOutputStream o = new FileOutputStream(t)) { o.write(d); o.getFD().sync(); }
        if (!t.renameTo(f)) throw new IOException("No pude guardar la copia en el teléfono");
    }
    private void keep(byte[] d, String name) throws IOException {        // Downloads/JIANT-SMK37 (before Android 10: the app's folder)
        if (Build.VERSION.SDK_INT >= 29) {
            ContentValues v = new ContentValues();
            v.put(MediaStore.MediaColumns.DISPLAY_NAME, name);
            v.put(MediaStore.MediaColumns.MIME_TYPE, "application/octet-stream");
            v.put(MediaStore.MediaColumns.RELATIVE_PATH, Environment.DIRECTORY_DOWNLOADS + "/JIANT-SMK37");
            Uri u = getContentResolver().insert(MediaStore.Downloads.EXTERNAL_CONTENT_URI, v);
            if (u == null) throw new IOException("No pude guardar la copia en Descargas");
            try (OutputStream o = getContentResolver().openOutputStream(u)) { o.write(d); }
        } else {
            put(new File(getExternalFilesDir(null), name), d);
        }
        say("Copia guardada: " + name);
    }
}

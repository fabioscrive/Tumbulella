package it.fabiobisesti.tumbulella;

import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.ContentValues;
import android.content.Intent;
import android.content.res.AssetFileDescriptor;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Rect;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioTrack;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.view.WindowManager;
import android.widget.FrameLayout;
import android.widget.Toast;
import java.io.File;
import java.io.FileInputStream;
import java.io.InputStream;
import java.io.OutputStream;

/** 'A tumbulella! per tablet e telefoni Android. Il gioco e' in C: qui ci sono schermo, tocco e suono. */
public class Gioco extends Activity implements SurfaceHolder.Callback, Runnable {
    private static final int L = 320, A = 200;
    private SurfaceView vista;
    private volatile boolean gira, suona;
    private Thread disegno, suono;

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        setVolumeControlStream(AudioManager.STREAM_MUSIC);
        boolean ok = false;
        try {
            AssetFileDescriptor f = getAssets().openFd("assets.bin");
            ok = Motore.avvia(f.getParcelFileDescriptor().getFd(), f.getStartOffset(), f.getLength(), getFilesDir().getAbsolutePath(), Build.VERSION.SDK_INT >= 29);
            f.close();
        } catch (java.io.IOException e) { ok = false; }
        if (!ok) { Toast.makeText(this, "Il gioco non riesce ad aprire i suoi file: prova a reinstallarlo.", Toast.LENGTH_LONG).show(); finish(); return; }
        final FrameLayout fondo = new FrameLayout(this);
        fondo.setBackgroundColor(0xff100818);
        vista = new SurfaceView(this);
        vista.getHolder().addCallback(this);
        fondo.addView(vista, new FrameLayout.LayoutParams(L, A, Gravity.CENTER));
        fondo.addOnLayoutChangeListener(new View.OnLayoutChangeListener() {
            @Override public void onLayoutChange(View v, int l, int t, int r, int b, int ol, int ot, int or, int ob) {
                final int w = r - l, h = b - t;
                if (w > 0 && h > 0) v.post(new Runnable() { @Override public void run() { adatta(w, h); } });
            }
        });
        fondo.setOnTouchListener(new View.OnTouchListener() { @Override public boolean onTouch(View v, MotionEvent e) { return tocca(e); } });
        setContentView(fondo);
        schermoIntero();
    }

    /** Il quadro del gioco e' 320x200: lo si ingrandisce di un numero intero e ci pensa lo schermo a rifinire la misura. */
    private void adatta(int w, int h) {
        float s = Math.min(w / (float) L, h / (float) A);
        int vw = Math.round(L * s), vh = Math.round(A * s);
        FrameLayout.LayoutParams p = (FrameLayout.LayoutParams) vista.getLayoutParams();
        if (p.width != vw || p.height != vh) { p.width = vw; p.height = vh; vista.setLayoutParams(p); }
        int k = Math.max(1, Math.min(8, (int) Math.ceil(s - 0.02f)));
        vista.getHolder().setFixedSize(L * k, A * k);
    }

    private boolean tocca(MotionEvent e) {
        if (vista == null || vista.getWidth() == 0) return true;
        int x = (int) Math.floor((e.getX() - vista.getLeft()) * L / vista.getWidth()), y = (int) Math.floor((e.getY() - vista.getTop()) * A / vista.getHeight());
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN: Motore.tocco(0, x, y); break;
            case MotionEvent.ACTION_MOVE: Motore.tocco(1, x, y); break;
            case MotionEvent.ACTION_UP: case MotionEvent.ACTION_CANCEL: Motore.tocco(2, x, y); break;
            default: break;
        }
        return true;
    }

    @SuppressWarnings("deprecation") private void schermoIntero() {
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
    }
    @Override public void onWindowFocusChanged(boolean si) { super.onWindowFocusChanged(si); if (si) schermoIntero(); }

    // ---- disegno
    @Override public void surfaceCreated(SurfaceHolder h) {}
    @Override public void surfaceChanged(SurfaceHolder h, int f, int w, int a) {
        ferma(); gira = true; disegno = new Thread(this, "disegno"); disegno.start();
    }
    @Override public void surfaceDestroyed(SurfaceHolder h) { ferma(); }
    private void ferma() {
        gira = false; Thread t = disegno; disegno = null;
        while (t != null && t.isAlive()) try { t.join(); } catch (InterruptedException e) { /* si aspetta ancora */ }
    }
    @Override public void run() {
        int[] px = new int[L * A]; Bitmap bmp = Bitmap.createBitmap(L, A, Bitmap.Config.ARGB_8888); bmp.setHasAlpha(false);
        Paint p = new Paint(); p.setFilterBitmap(false); p.setAntiAlias(false); p.setDither(false);
        Rect r = new Rect(); boolean veloce = true; long prima = System.nanoTime();
        while (gira) {
            long ora = System.nanoTime(); int esito = Motore.quadro(px, (ora - prima) / 1e9f); prima = ora;
            bmp.setPixels(px, 0, L, 0, 0, L, A);
            Surface s = vista.getHolder().getSurface(); Canvas c = null;
            if (s != null && s.isValid()) {
                if (veloce) try { c = s.lockHardwareCanvas(); } catch (RuntimeException e) { veloce = false; }
                if (c == null) try { c = s.lockCanvas(null); } catch (RuntimeException e) { c = null; }
            }
            if (c != null) {
                r.set(0, 0, c.getWidth(), c.getHeight()); c.drawBitmap(bmp, null, r, p);
                try { s.unlockCanvasAndPost(c); } catch (RuntimeException e) { veloce = false; }
            }
            if (esito != 0) avviso(esito);
            long resta = 16 - (System.nanoTime() - ora) / 1000000;
            if (resta > 0) try { Thread.sleep(resta); } catch (InterruptedException e) { /* si continua */ }
        }
    }
    private void avviso(final int e) {
        runOnUiThread(new Runnable() { @Override public void run() {
            if ((e & 2) != 0) copiaInDownload();
            if ((e & 4) != 0) apriPdf();
            if ((e & 1) != 0) finishAndRemoveTask();
        } });
    }

    // ---- cartelle in PDF
    private void copiaInDownload() { // da Android 10 in poi non serve alcun permesso
        if (Build.VERSION.SDK_INT < 29) return;
        Uri u = null;
        try {
            ContentValues v = new ContentValues(); v.put("_display_name", Pdf.NOME); v.put("mime_type", "application/pdf");
            u = getContentResolver().insert(Uri.parse("content://media/external/downloads"), v);
            if (u == null) throw new java.io.IOException("Download non disponibile");
            InputStream i = new FileInputStream(new File(getFilesDir(), Pdf.NOME));
            try { OutputStream o = getContentResolver().openOutputStream(u); try { byte[] b = new byte[16384]; int n; while ((n = i.read(b)) > 0) o.write(b, 0, n); } finally { if (o != null) o.close(); } } finally { i.close(); }
        } catch (Exception e) {
            if (u != null) try { getContentResolver().delete(u, null, null); } catch (RuntimeException x) { /* niente da togliere */ }
            Toast.makeText(this, "Non riesco a copiarlo in Download: usa \"Apri il PDF\".", Toast.LENGTH_LONG).show();
        }
    }
    private void apriPdf() {
        Intent i = new Intent(Intent.ACTION_VIEW).setDataAndType(Pdf.URI, "application/pdf").addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        try { startActivity(i); } catch (ActivityNotFoundException e) { Toast.makeText(this, "Serve un'app per leggere i PDF.", Toast.LENGTH_LONG).show(); }
    }

    // ---- suono
    @SuppressWarnings("deprecation") private void avviaSuono() {
        if (suona) return; suona = true;
        suono = new Thread(new Runnable() { @Override public void run() {
            int m = AudioTrack.getMinBufferSize(24000, AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT); if (m <= 0) m = 4800;
            AudioTrack t;
            try { t = new AudioTrack(AudioManager.STREAM_MUSIC, 24000, AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT, Math.max(m, 2400), AudioTrack.MODE_STREAM); } catch (IllegalArgumentException e) { return; }
            if (t.getState() != AudioTrack.STATE_INITIALIZED) { t.release(); return; }
            short[] b = new short[480];
            try { t.play(); while (suona) { Motore.audio(b, b.length); if (t.write(b, 0, b.length) < 0) break; } t.pause(); t.flush(); } catch (IllegalStateException e) { /* uscita audio persa */ }
            t.release();
        } }, "suono");
        suono.start();
    }
    private void fermaSuono() {
        suona = false; Thread t = suono; suono = null;
        if (t != null) try { t.join(1000); } catch (InterruptedException e) { /* finira' da solo */ }
    }
    @Override protected void onResume() { super.onResume(); if (vista != null) { avviaSuono(); schermoIntero(); } }
    @Override protected void onPause() { super.onPause(); if (vista != null) { fermaSuono(); Motore.pausa(); } }

    // ---- tasto Indietro, pad e tastiera
    @SuppressWarnings("deprecation") @Override public void onBackPressed() { if (!Motore.tasto(0, true)) moveTaskToBack(true); }
    private static int codice(int k) { // gli stessi numeri di sorgenti/main.c
        switch (k) {
            case KeyEvent.KEYCODE_DPAD_UP: return 1; case KeyEvent.KEYCODE_DPAD_DOWN: return 2; case KeyEvent.KEYCODE_DPAD_LEFT: return 3; case KeyEvent.KEYCODE_DPAD_RIGHT: return 4;
            case KeyEvent.KEYCODE_BUTTON_A: case KeyEvent.KEYCODE_DPAD_CENTER: case KeyEvent.KEYCODE_ENTER: case KeyEvent.KEYCODE_SPACE: return 5;
            case KeyEvent.KEYCODE_BUTTON_B: return 6; case KeyEvent.KEYCODE_BUTTON_X: return 7; case KeyEvent.KEYCODE_BUTTON_Y: return 8;
            case KeyEvent.KEYCODE_BUTTON_START: case KeyEvent.KEYCODE_MENU: case KeyEvent.KEYCODE_TAB: return 9;
            case KeyEvent.KEYCODE_BUTTON_L1: return 10; case KeyEvent.KEYCODE_BUTTON_R1: return 11;
            default: return -1;
        }
    }
    @Override public boolean onKeyDown(int k, KeyEvent e) { int c = codice(k); if (c < 0) return super.onKeyDown(k, e); if (e.getRepeatCount() == 0) Motore.tasto(c, true); return true; }
    @Override public boolean onKeyUp(int k, KeyEvent e) { int c = codice(k); if (c < 0) return super.onKeyUp(k, e); Motore.tasto(c, false); return true; }
}

package it.fabiobisesti.tumbulella;

/** Le funzioni del gioco scritte in C (android/ponte.c). */
final class Motore {
    static { System.loadLibrary("tumbulella"); }
    static native boolean avvia(int fd, long inizio, long lunghezza, String cartella, boolean download);
    static native int quadro(int[] pixel, float secondi);
    static native void tocco(int azione, int x, int y);
    static native boolean tasto(int tasto, boolean giu);
    static native void audio(short[] campioni, int quanti);
    static native void pausa();
    private Motore() {}
}

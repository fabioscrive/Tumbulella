package it.fabiobisesti.tumbulella;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import java.io.File;
import java.io.FileNotFoundException;

/** Fa leggere ai lettori di PDF solo il file delle cartelle, e solo quando si preme "Apri il PDF". */
public class Pdf extends ContentProvider {
    static final String NOME = "Tumbulella-cartelle.pdf";
    static final Uri URI = Uri.parse("content://it.fabiobisesti.tumbulella.pdf/" + NOME);
    private File file() { return new File(getContext().getFilesDir(), NOME); }
    @Override public boolean onCreate() { return true; }
    @Override public String getType(Uri u) { return "application/pdf"; }
    @Override public ParcelFileDescriptor openFile(Uri u, String modo) throws FileNotFoundException {
        return ParcelFileDescriptor.open(file(), ParcelFileDescriptor.MODE_READ_ONLY);
    }
    @Override public Cursor query(Uri u, String[] col, String s, String[] a, String o) {
        if (col == null) col = new String[] {"_display_name", "_size"};
        Object[] r = new Object[col.length];
        for (int i = 0; i < col.length; i++) r[i] = "_display_name".equals(col[i]) ? NOME : "_size".equals(col[i]) ? (Object) file().length() : null;
        MatrixCursor c = new MatrixCursor(col); c.addRow(r); return c;
    }
    @Override public Uri insert(Uri u, ContentValues v) { return null; }
    @Override public int delete(Uri u, String s, String[] a) { return 0; }
    @Override public int update(Uri u, ContentValues v, String s, String[] a) { return 0; }
}

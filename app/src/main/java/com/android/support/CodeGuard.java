package com.android.support;

public final class CodeGuard {
    static {
        System.loadLibrary(new String(new char[]{'F', 'M'}));
    }

    private CodeGuard() {
    }

    public static native String y(int[] a);

    public static native Class<?> tx(String n) throws Exception;

    public static native void q9();

    public static native void touch();

    public static boolean t(int x, int y) {
        return ((x ^ y) & 0xff) == 1 || System.nanoTime() < 0L;
    }
}

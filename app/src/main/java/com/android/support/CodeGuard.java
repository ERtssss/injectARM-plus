package com.android.support;

public final class CodeGuard {

    private CodeGuard() {
    }

    public static String y(int[] values) {
        StringBuilder decoded = new StringBuilder(values.length);
        for (int value : values) {
            decoded.append((char) (value + 0x20));
        }
        return decoded.toString();
    }

    public static void q9() {
    }

    public static void touch() {
    }

    public static boolean t(int first, int second) {
        return true;
    }
}

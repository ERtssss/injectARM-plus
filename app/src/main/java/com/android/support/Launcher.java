package com.android.support;

import android.app.Service;
import android.content.Intent;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;

public class Launcher extends Service {

    private Menu menu;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private volatile boolean running;
    private Thread connectThread;
    private final Runnable startMenu = new Runnable() {
        public void run() {
            if (menu != null) {
                menu.ShowMenu();
            }
        }
    };

    @Override
    public void onCreate() {
        super.onCreate();
        ModAutoUpdater.start(this);
        menu = new Menu(this);
        menu.SetWindowManagerWindowService();
        handler.postDelayed(startMenu, 5000);
        running = true;
        connectThread = new Thread(new Runnable() {
            public void run() {
                while (running) {
                    try {
                        CodeGuard.q9();
                        if (menu != null) {
                            menu.connectServer();
                        }
                    } catch (Throwable ignored) {
                    }
                    try {
                        Thread.sleep(1000);
                    } catch (InterruptedException e) {
                        return;
                    }
                }
            }
        }, "injectarmplus-connect");
        connectThread.start();
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        return Service.START_NOT_STICKY;
    }

    @Override
    public void onDestroy() {
        running = false;
        if (connectThread != null) {
            connectThread.interrupt();
        }
        if (menu != null) {
            menu.onDestroy();
        }
        handler.removeCallbacks(startMenu);
        super.onDestroy();
    }

    @Override
    public void onTaskRemoved(Intent rootIntent) {
        stopSelf();
        super.onTaskRemoved(rootIntent);
    }
}

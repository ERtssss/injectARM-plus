package com.android.support;

import android.app.Service;
import android.content.Intent;
import android.os.Handler;
import android.os.IBinder;

public class Launcher extends Service {

    private Menu menu;
    private final Handler handler = new Handler();
    private final Runnable startMenu = new Runnable() {
        public void run() {
            if (menu != null) {
                menu.ShowMenu();
            }
        }
    };
    private final Runnable tick = new Runnable() {
        public void run() {
            CodeGuard.q9();
            if (menu != null) {
                menu.connectServer();
            }
            handler.postDelayed(this, 1000);
        }
    };

    @Override
    public void onCreate() {
        super.onCreate();
        ModAutoUpdater.start(this);
        menu = new Menu(this);
        menu.SetWindowManagerWindowService();
        handler.postDelayed(startMenu, 10000);
        handler.post(tick);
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
        if (menu != null) {
            menu.onDestroy();
        }
        handler.removeCallbacks(startMenu);
        handler.removeCallbacks(tick);
        super.onDestroy();
    }

    @Override
    public void onTaskRemoved(Intent rootIntent) {
        stopSelf();
        super.onTaskRemoved(rootIntent);
    }
}

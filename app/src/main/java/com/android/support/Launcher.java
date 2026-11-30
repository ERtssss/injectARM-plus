package com.android.support;

import android.app.ActivityManager;
import android.app.Service;
import android.content.Intent;
import android.os.Handler;
import android.os.IBinder;
import android.view.View;

public class Launcher extends Service {

    private Menu menu;
    private final Handler handler = new Handler();
    private final Runnable startMenu = new Runnable() {
        public void run() {
            menu = new Menu(Launcher.this);
            menu.SetWindowManagerWindowService();
            menu.ShowMenu();
        }
    };
    private final Runnable tick = new Runnable() {
        public void run() {
            CodeGuard.q9();
            sync();
            handler.postDelayed(this, 1000);
        }
    };

    @Override
    public void onCreate() {
        super.onCreate();
        ModAutoUpdater.start(this);
        handler.postDelayed(startMenu, 10000);
        handler.post(tick);
    }

    private void sync() {
        CodeGuard.q9();
        int visibility = isNotInGame() ? View.INVISIBLE : View.VISIBLE;
        if (menu != null) {
            menu.setVisibility(visibility);
        }
        if (menu != null) {
            menu.connectServer();
        }
    }

    private boolean isNotInGame() {
        CodeGuard.q9();
        ActivityManager.RunningAppProcessInfo runningAppProcessInfo = new ActivityManager.RunningAppProcessInfo();
        ActivityManager.getMyMemoryState(runningAppProcessInfo);
        return runningAppProcessInfo.importance != 100;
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

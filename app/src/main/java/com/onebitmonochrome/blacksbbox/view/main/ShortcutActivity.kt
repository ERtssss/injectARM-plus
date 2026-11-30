package com.onebitmonochrome.blacksbbox.view.main

import android.os.Bundle
import androidx.appcompat.app.AppCompatActivity
import androidx.lifecycle.lifecycleScope
import kotlinx.coroutines.launch
import com.android.support.Main
import com.onebitmonochrome.blacksbbox.app.ModMenuLauncher
import top.niunaijun.blackbox.BlackBoxCore


class ShortcutActivity:AppCompatActivity() {

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        val pkg = intent.getStringExtra("pkg")
        val userID = intent.getIntExtra("userId",0)

        lifecycleScope.launch {
            BlackBoxCore.get().launchApk(pkg, userID)
            if (pkg == ModMenuLauncher.TARGET_PACKAGE) {
                Main.Start(this@ShortcutActivity)
            }
            finish()
        }
    }
}
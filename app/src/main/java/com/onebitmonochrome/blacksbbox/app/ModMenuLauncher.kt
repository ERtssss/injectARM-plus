package com.onebitmonochrome.blacksbbox.app

import android.content.Context
import android.widget.Toast
import com.android.support.Main
import top.niunaijun.blackbox.BlackBoxCore

object ModMenuLauncher {

    fun launch(context: Context, packageName: String, userId: Int) {
        try {
            val core = BlackBoxCore.get()
            if (!core.isInstalled(packageName, userId)) {
                val result = core.installPackageAsUser(packageName, userId)
                if (!result.success) {
                    Toast.makeText(context, "Install failed: ${result.msg}", Toast.LENGTH_LONG).show()
                    return
                }
            }
            if (!core.launchApk(packageName, userId)) {
                Toast.makeText(context, "Launch failed: $packageName", Toast.LENGTH_LONG).show()
                return
            }
            Main.Start(context)
        } catch (e: Exception) {
            Toast.makeText(context, "Inject failed: ${e.message}", Toast.LENGTH_LONG).show()
        }
    }
}

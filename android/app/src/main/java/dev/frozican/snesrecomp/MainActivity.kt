package dev.frozican.snesrecomp

import android.app.Activity
import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.widget.Button
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import java.io.File

class MainActivity : Activity() {
    private lateinit var output: TextView
    external fun inspectRomNative(path: String): String

    companion object {
        init { System.loadLibrary("snescore") }
        private const val REQUEST_ROM = 4102
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val layout = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(24, 28, 24, 24)
        }
        layout.addView(TextView(this).apply { text = "SNES Recomp"; textSize = 26f })
        layout.addView(TextView(this).apply {
            text = "Android native-core preview · ROM inspection only"
            textSize = 14f
            setPadding(0, 8, 0, 20)
        })
        layout.addView(Button(this).apply {
            text = "Select .sfc / .smc ROM"
            setOnClickListener {
                val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
                    addCategory(Intent.CATEGORY_OPENABLE)
                    type = "*/*"
                }
                startActivityForResult(intent, REQUEST_ROM)
            }
        })
        output = TextView(this).apply {
            text = "Choose a ROM to inspect its cartridge header.\n\nThis preview does not run games yet."
            textSize = 15f
            setTextIsSelectable(true)
            setPadding(0, 22, 0, 0)
        }
        layout.addView(output)
        setContentView(ScrollView(this).apply { addView(layout) })
    }

    @Deprecated("Retained for broad device compatibility")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (requestCode != REQUEST_ROM || resultCode != Activity.RESULT_OK) return
        val uri: Uri = data?.data ?: return
        output.text = "Reading ROM…"
        try {
            val file = File(cacheDir, "selected-rom.sfc")
            contentResolver.openInputStream(uri).use { input ->
                requireNotNull(input) { "Could not open selected file." }
                file.outputStream().use { outputStream -> input.copyTo(outputStream) }
            }
            output.text = inspectRomNative(file.absolutePath)
            file.delete()
        } catch (error: Exception) {
            output.text = "Could not inspect ROM: ${error.message}"
        }
    }
}

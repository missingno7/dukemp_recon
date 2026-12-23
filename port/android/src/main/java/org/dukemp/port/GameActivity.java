package org.dukemp.port;

import android.content.Intent;
import android.hardware.display.DisplayManager;
import android.media.AudioAttributes;
import android.media.AudioFocusRequest;
import android.media.AudioManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.system.ErrnoException;
import android.system.Os;
import android.util.Log;
import android.view.Display;
import android.view.Gravity;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.TextView;

import java.io.File;
import java.util.List;
import java.util.concurrent.CountDownLatch;

import org.libsdl.app.SDLActivity;

/**
 * The only screen of the app: SDL's activity, which runs the program. Added here: the choice of the folder with the game on the first start,
 * a thread with a large stack for the engine, the audio focus, and the refresh rate of the screen.
 */
public class GameActivity extends SDLActivity {
    private static final int PICK_FOLDER = 1;

    /** Opens when the files of the game are there; the engine waits for it. */
    private final CountDownLatch ready = new CountDownLatch(1);
    private File data;
    private AudioManager audio;
    private AudioFocusRequest focus;

    private LinearLayout setup;
    private TextView message;
    private ProgressBar bar;
    private Button choose;

    private static native void silence(boolean on);
    private static native void refreshRate(float rate);

    @Override
    protected void onCreate(Bundle saved) {
        // The app's own folder on the shared storage: a computer reaches it over USB, and it goes with the app.
        File home = getExternalFilesDir(null);
        if (home == null)
            home = getFilesDir();
        data = new File(home, "game");
        // port/platform/sdl_main.cpp reads these. Files that the game writes go to home, those of the game are only read.
        set("DUKEMP_HOME", home.getPath());
        set("DUKEMP_DATA", data.getPath());
        if (BuildConfig.DEBUG)
            tests(getIntent());
        super.onCreate(saved);
        if (mBrokenLibraries)
            return;

        audio = getSystemService(AudioManager.class);
        focus = new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
            .setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).build())
            .setOnAudioFocusChangeListener(change -> silence(change != AudioManager.AUDIOFOCUS_GAIN)).build();

        getSystemService(DisplayManager.class).registerDisplayListener(display, null);
        mSurface.getHolder().addCallback(new SurfaceHolder.Callback() {
            @Override
            public void surfaceCreated(SurfaceHolder holder) { }

            @Override
            public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) { fastest(); }

            @Override
            public void surfaceDestroyed(SurfaceHolder holder) { }
        });
        fastest();

        List<String> missing = GameFiles.missing(data);
        if (missing.isEmpty())
            ready.countDown();
        else
            showSetup(data.exists() ? "Files of the game are missing: " + String.join(", ", missing) : null);
    }

    private final DisplayManager.DisplayListener display = new DisplayManager.DisplayListener() {
        @Override
        public void onDisplayAdded(int id) { }

        @Override
        public void onDisplayRemoved(int id) { }

        @Override
        public void onDisplayChanged(int id) {
            float rate = getWindowManager().getDefaultDisplay().getRefreshRate();
            refreshRate(rate);
            Log.i("DukeMP", "screen now " + rate + " Hz");
        }
    };

    /** Asks for the highest rate that the screen has at its present size. SDL does not, and Android then often stays at 60. The system may still decide otherwise. */
    private void fastest() {
        Display d = getWindowManager().getDefaultDisplay();
        Display.Mode now = d.getMode(), best = now;
        for (Display.Mode m : d.getSupportedModes())
            if (m.getPhysicalWidth() == now.getPhysicalWidth() && m.getPhysicalHeight() == now.getPhysicalHeight() && m.getRefreshRate() > best.getRefreshRate())
                best = m;
        WindowManager.LayoutParams p = getWindow().getAttributes();
        if (p.preferredDisplayModeId != best.getModeId()) {
            p.preferredDisplayModeId = best.getModeId();
            getWindow().setAttributes(p);
        }
        Surface s = mSurface.getHolder().getSurface();
        if (Build.VERSION.SDK_INT >= 30 && s != null && s.isValid())
            s.setFrameRate(best.getRefreshRate(), Surface.FRAME_RATE_COMPATIBILITY_DEFAULT);
        refreshRate(d.getRefreshRate());
        Log.i("DukeMP", "screen " + now.getPhysicalWidth() + "x" + now.getPhysicalHeight() + ", " + d.getRefreshRate() + " Hz, asked for " + best.getRefreshRate());
    }

    private static void set(String name, String value) {
        try {
            Os.setenv(name, value, true);
        } catch (ErrnoException e) {
            Log.e("DukeMP", name, e);
        }
    }

    /** port/tests/android.py passes the variables of the tests with the start: am start --es DUKEMP_SCRIPT script.txt */
    private static void tests(Intent intent) {
        Bundle extras = intent.getExtras();
        if (extras != null)
            for (String name : extras.keySet())
                if (name.startsWith("DUKEMP_") || name.startsWith("SDL_"))
                    set(name, extras.getString(name, ""));
    }

    /** Called on SDL's thread. That one has the usual stack of 1 MB; the engine puts large buffers on it (_alloca). */
    @Override
    protected void main() {
        try {
            ready.await();
            Thread engine = new Thread(null, () -> {
                nativeInitMainThread();
                super.main();
                nativeCleanupMainThread();
            }, "engine", 16 << 20);
            engine.setPriority(Thread.currentThread().getPriority());
            engine.start();
            engine.join();
        } catch (InterruptedException e) {
            Log.i("DukeMP", "closed before the start");
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (focus != null)
            silence(audio.requestAudioFocus(focus) != AudioManager.AUDIOFOCUS_REQUEST_GRANTED);
    }

    @Override
    protected void onPause() {
        super.onPause();
        if (focus != null)
            audio.abandonAudioFocusRequest(focus);
    }

    @Override
    protected void onDestroy() {
        if (ready.getCount() > 0 && mSDLThread != null)
            mSDLThread.interrupt();
        getSystemService(DisplayManager.class).unregisterDisplayListener(display);
        super.onDestroy();
        // The variables of the engine are used up; the next start needs a new process.
        System.exit(0);
    }

    // The first start -------------------------------------------------------------------------------------------------------------------

    private void showSetup(String problem) {
        int space = (int) (16 * getResources().getDisplayMetrics().density);
        setup = new LinearLayout(this);
        setup.setOrientation(LinearLayout.VERTICAL);
        setup.setGravity(Gravity.CENTER);
        setup.setPadding(4 * space, space, 4 * space, space);
        setup.setBackgroundColor(0xff101010);
        message = new TextView(this);
        message.setTextSize(18);
        message.setTextColor(0xffe0e0e0);
        message.setGravity(Gravity.CENTER);
        setup.addView(message);
        bar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        bar.setMax(1000);
        setup.addView(bar, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        choose = new Button(this);
        choose.setText("Choose the folder");
        choose.setOnClickListener(v -> startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), PICK_FOLDER));
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        p.topMargin = space;
        setup.addView(choose, p);
        addContentView(setup, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        ask(problem);
    }

    private void ask(String problem) {
        message.setText((problem != null ? problem + "\n\n" : "")
            + "This app has no game in it. Copy the folder of your own installation of Duke Nukem: Manhattan Project (with prism3d.ini and the folder duke) "
            + "to this device, then choose it here. The app makes its own copy of about 230 MB.");
        bar.setVisibility(View.INVISIBLE);
        choose.setVisibility(View.VISIBLE);
    }

    @Override
    protected void onActivityResult(int request, int result, Intent intent) {
        super.onActivityResult(request, result, intent);
        if (request != PICK_FOLDER || result != RESULT_OK || intent == null || intent.getData() == null || setup == null)
            return;
        Uri folder = intent.getData();
        message.setText("Copying the files of the game...");
        bar.setProgress(0);
        bar.setVisibility(View.VISIBLE);
        choose.setVisibility(View.INVISIBLE);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        new Thread(() -> {
            String problem = null;
            try {
                new GameFiles(getContentResolver(), folder).copyTo(data, (done, total) -> bar.setProgress((int) (done * 1000 / Math.max(total, 1))));
            } catch (Exception e) {
                Log.e("DukeMP", "copy", e);
                problem = e.getMessage() != null ? e.getMessage() : e.toString();
            }
            String p = problem;
            runOnUiThread(() -> {
                getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                if (p != null) {
                    ask(p);
                    return;
                }
                ((ViewGroup) setup.getParent()).removeView(setup);
                setup = null;
                ready.countDown();
            });
        }, "copy").start();
    }
}

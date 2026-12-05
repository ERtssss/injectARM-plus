//Please don't replace listeners with lambda!

package com.android.support;

import android.annotation.SuppressLint;
import android.animation.ObjectAnimator;
import android.app.Activity;
import android.app.AlertDialog;
import android.app.Service;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.res.ColorStateList;
import android.graphics.Color;
import android.graphics.PixelFormat;
import android.graphics.PorterDuff;
import android.graphics.Typeface;
import android.graphics.drawable.ClipDrawable;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.LayerDrawable;
import android.graphics.drawable.StateListDrawable;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.text.Html;
import android.text.InputFilter;
import android.text.InputType;
import android.text.SpannableString;
import android.text.Spanned;
import android.text.TextUtils;
import android.text.method.DigitsKeyListener;
import android.text.style.ForegroundColorSpan;
import android.text.style.RelativeSizeSpan;
import android.text.style.StyleSpan;
import android.util.Log;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.view.ViewTreeObserver;
import android.view.animation.DecelerateInterpolator;
import android.view.animation.OvershootInterpolator;
import android.view.inputmethod.InputMethodManager;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.CheckBox;
import android.widget.CompoundButton;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.RadioButton;
import android.widget.RadioGroup;
import android.widget.RelativeLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.Spinner;
import android.widget.TextView;

import java.util.Arrays;
import java.util.LinkedList;
import java.util.List;

import static android.view.ViewGroup.LayoutParams.WRAP_CONTENT;
import static android.view.ViewGroup.LayoutParams.MATCH_PARENT;
import static android.view.WindowManager.LayoutParams.FLAG_TRANSLUCENT_STATUS;
import static android.widget.RelativeLayout.ALIGN_PARENT_LEFT;

import org.xml.sax.ErrorHandler;

public class Menu {
    //********** Here you can easly change the zc42 appearance **********//

    //region Variable
    public static final String TAG = CodeGuard.y(new int[]{0x002d,0x004f,0x0044,0x003f,0x002d,0x0045,0x004e,0x0055}); //Tag for logcat

    int TEXT_COLOR = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0025,0x0021,0x0026,0x0017,0x0026,0x0026}));
    int TEXT_COLOR_2 = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0026,0x0026,0x0026,0x0026,0x0026,0x0026,0x0026,0x0026}));
    int TEXT_MUTED = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0018,0x0026,0x0021,0x0015,0x0022,0x0023}));
    int MENU_BG_COLOR = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0014,0x0024,0x0010,0x0022,0x0010,0x0025,0x0011,0x0013})); //#AARRGGBB - scrim over the snow
    int MENU_FEATURE_BG_COLOR = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0010,0x0010,0x0010,0x0010,0x0010,0x0010,0x0010,0x0010})); //Transparent, the snow is the background
    int MENU_WIDTH = 372;
    int MENU_HEIGHT = 210;
    int POS_X = 8;
    int POS_Y = 100;

    int MENU_CORNER = 18;
    int ICON_SIZE = 45; //Change both zc77 and zc78 of image
    float ICON_ALPHA = 1f; //Transparent
    int OPEN_BTN_SIZE = 66; //Square zc19 (in dp)
    int OPEN_BTN_COLOR = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0026,0x0010,0x0010,0x0024,0x0011,0x0010,0x0011,0x0014}));
    int OPEN_BTN_BORDER = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0014,0x0024,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026}));
    int OPEN_BTN_TEXT = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0026,0x0026,0x0024,0x0023,0x0026,0x0012,0x0026,0x0026}));
    int ACCENT = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026}));
    int ACCENT_2 = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0013,0x0025,0x0018,0x0026,0x0024,0x0010}));
    int ACCENT_DIM = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0014,0x0024,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026}));
    int ROW_BG = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0022,0x0013,0x0011,0x0016,0x0011,0x0023,0x0012,0x0014}));
    int ROW_BG_PRESSED = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0025,0x0010,0x0012,0x0014,0x0012,0x0026,0x0013,0x0022}));
    int ROW_BORDER = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0011,0x0026,0x0026,0x0026,0x0026,0x0026,0x0026,0x0026}));
    int PANEL_BORDER = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0013,0x0013,0x0026,0x0026,0x0026,0x0026,0x0026,0x0026}));
    String MENU_TITLE = CodeGuard.y(new int[]{0x0026,0x0032,0x002f,0x0033,0x0034,0x0000,0x002d,0x0025,0x002e,0x0035});
    String MENU_SUBTITLE = "By Saalpa • <b>frost</b> edition • v4.0";
    int BtnON = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0011,0x0042,0x0015,0x0045,0x0012,0x0010}));
    int BtnOFF = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0017,0x0046,0x0010,0x0010,0x0010,0x0010}));
    int CheckBoxColor = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026}));
    int RadioColor = Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026}));
    //********************************************************************//

    RelativeLayout mCollapsed, mRootContainer;
    LinearLayout mExpanded, mods, mCollapse;
    LinearLayout sideNav, contentColumn;
    LinearLayout[] categoryViews = new LinearLayout[6];
    TextView[] navButtons = new TextView[6];
    String[] allFeatures;
    final String[] CATEGORIES = {"COMBAT", "VISUALS", "WEAPONS", "MOVE", "PLAYER", "MISC"};
    final int[][] CATEGORY_INDEXES = {
            {11, 26, 30, 31, 34, 37, 38, 39, 40, 41, 57, 8},
            {10, 29, 36, 35, 42, 43, 44, 45, 46, 47, 48, 49, 52, 53, 54, 55, 56, 58, 59, 61, 62, 50},
            {1, 2, 3, 4, 12, 13, 9},
            {7, 32, 6, 15, 17, 16, 5, 25, 33},
            {0, 14, 23, 28, 24, 20, 21, 18, 19},
            {27, 51, 22, 60}
    };
    int activeCategory = 0;
    LinearLayout.LayoutParams scrlLLExpanded, scrlLL;
    WindowManager mWindowManager;
    WindowManager.LayoutParams vmParams;
    FrameLayout rootFrame;
    SnowView mExpandedContainer; //Menu container that draws the falling snow in the background
    TextView openButton; //Button that opens the mod zc42
    TextView zc61; //Title of the zc42
    View scrollIndicator; //Thin scroll bar of the zc48 zc22
    ObjectAnimator pulseAnimator; //Soft breathing animation of the OPEN zc19
    ScrollView scrollView;
    boolean stopChecking, overlayRequired;
    boolean animating; //True while an open/close animation is running
    boolean menuOpen; //True while the expanded zc42 is visible
    Context getContext;

    //initialize methods from the native library
    native void Init(Context zc01, TextView zc61, TextView subTitle);

    native String Icon();

    native String IconWebViewData();

    native String[] GetFeatureList();


    native boolean IsGameLibLoaded();

    native void InitServer();

    native String Diag();

    native String[] SettingsList();

    native boolean IsConnected();

    native void Stop();

    public void connectServer() {
        if (android.os.Looper.myLooper() == android.os.Looper.getMainLooper()) {
            new Thread(new Runnable() {
                public void run() {
                    try {
                        InitServer();
                    } catch (Throwable ignored) {
                    }
                }
            }, "injectarmplus-connect").start();
            return;
        }
        InitServer();
    }

    public String getLogsSafe() {
        try {
            return top.niunaijun.blackbox.core.NativeCore.getLogs();
        } catch (Throwable t) {
            return "log err:" + t;
        }
    }

    //Here we write the code for our Menu
    // Reference: https://www.androidhive.info/2016/11/android-floating-widget-like-facebook-chat-head/
    public Menu(Context zc01) {
        CodeGuard.q9();

        getContext = zc01;
        CodeGuard.touch();
        Preferences.zc01 = zc01;
        Preferences.context = zc01;
        rootFrame = new FrameLayout(zc01); // Global markup
        rootFrame.setOnTouchListener(onTouchListener());
        mRootContainer = new RelativeLayout(zc01); // Markup on which two markups of the icon and the zc42 itself will be placed
        mCollapsed = new RelativeLayout(zc01); // Markup of the icon (when the zc42 is minimized)
        mCollapsed.setVisibility(View.VISIBLE);
        mCollapsed.setAlpha(ICON_ALPHA);

        //********** The zc56 of the mod zc42 **********
        mExpandedContainer = new SnowView(zc01); //Draws the falling snow and holds the zc42 content
        mExpandedContainer.setVisibility(View.GONE);
        mExpandedContainer.setLayoutParams(new RelativeLayout.LayoutParams(dp(MENU_WIDTH), WRAP_CONTENT));

        mExpanded = new LinearLayout(zc01); // Menu markup (when the zc42 is expanded)
        mExpanded.setVisibility(View.VISIBLE);
        mExpanded.setBackground(roundedScrim());
        mExpanded.setOrientation(LinearLayout.VERTICAL);
        mExpanded.setLayoutParams(new FrameLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT));

        //********** The OPEN zc19 to open mod zc42 **********
        openButton = new TextView(zc01);
        openButton.setGravity(Gravity.CENTER);
        openButton.setTypeface(Typeface.DEFAULT_BOLD);
        openButton.setIncludeFontPadding(false);
        openButton.setLineSpacing(0f, 0.9f);
        openButton.setLetterSpacing(0.1f);
        SpannableString openText = new SpannableString("❄\nOPEN");
        openText.setSpan(new ForegroundColorSpan(ACCENT), 0, 1, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
        openText.setSpan(new RelativeSizeSpan(1.6f), 0, 1, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
        openText.setSpan(new ForegroundColorSpan(OPEN_BTN_TEXT), 2, 6, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
        openText.setSpan(new RelativeSizeSpan(0.85f), 2, 6, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
        openText.setSpan(new StyleSpan(Typeface.BOLD), 2, 6, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
        openButton.setText(openText);
        GradientDrawable openOuter = new GradientDrawable(GradientDrawable.Orientation.TL_BR,
                new int[]{ACCENT, ACCENT_2, Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0013,0x0013,0x0026,0x0026,0x0026,0x0026,0x0026,0x0026}))});
        openOuter.setCornerRadius(dp(15));
        GradientDrawable openInner = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0026,0x0026,0x0011,0x0023,0x0012,0x0017,0x0013,0x0013})), Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0026,0x0026,0x0010,0x0021,0x0010,0x0025,0x0011,0x0013}))});
        openInner.setCornerRadius(dp(14));
        LayerDrawable gdOpenBtn = new LayerDrawable(new Drawable[]{openOuter, openInner});
        gdOpenBtn.setLayerInset(1, dp(1), dp(1), dp(1), dp(1));
        openButton.setBackground(gdOpenBtn);
        RelativeLayout.LayoutParams rlOpenBtn = new RelativeLayout.LayoutParams(dp(OPEN_BTN_SIZE), dp(OPEN_BTN_SIZE));
        rlOpenBtn.addRule(ALIGN_PARENT_LEFT);
        openButton.setLayoutParams(rlOpenBtn);
        openButton.setOnTouchListener(onTouchListener());

        //The webview icon is not used anymore, the OPEN zc19 replaced it

        //********** Title **********
        //Custom header: badge with a snowflake, name, version chip and an accent line
        LinearLayout titleText = new LinearLayout(zc01);
        titleText.setOrientation(LinearLayout.VERTICAL);
        titleText.setPadding(dp(12), dp(12), dp(12), dp(2));
        GradientDrawable headerBg = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0013,0x0024,0x0011,0x0016,0x0012,0x0012,0x0012,0x0025})), Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0010,0x0010,0x0011,0x0012,0x0011,0x0021,0x0012,0x0013}))});
        headerBg.setCornerRadii(new float[]{
                0f, 0f,
                dp(MENU_CORNER), dp(MENU_CORNER),
                0f, 0f, 0f, 0f
        });
        titleText.setBackground(headerBg);

        LinearLayout titleRow = new LinearLayout(zc01);
        titleRow.setOrientation(LinearLayout.HORIZONTAL);
        titleRow.setGravity(Gravity.CENTER_VERTICAL);

        TextView logo = new TextView(zc01);
        logo.setText("❄");
        logo.setTextColor(Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0026,0x0026,0x0010,0x0018,0x0011,0x0012,0x0011,0x0021})));
        logo.setTextSize(17f);
        logo.setGravity(Gravity.CENTER);
        GradientDrawable badge = new GradientDrawable(GradientDrawable.Orientation.TL_BR,
                new int[]{ACCENT, ACCENT_2});
        badge.setCornerRadius(dp(10));
        logo.setBackground(badge);
        LinearLayout.LayoutParams badgeParams = new LinearLayout.LayoutParams(dp(30), dp(30));
        badgeParams.rightMargin = dp(9);
        logo.setLayoutParams(badgeParams);
        titleRow.addView(logo);

        zc61 = new TextView(zc01);
        zc61.setTextColor(Color.WHITE);
        zc61.setTextSize(15.5f);
        zc61.setTypeface(null, Typeface.BOLD);
        zc61.setLetterSpacing(0.08f);
        zc61.setGravity(Gravity.CENTER_VERTICAL);
        titleRow.addView(zc61, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        TextView chip = new TextView(zc01);
        chip.setText(CodeGuard.y(new int[]{0x0056,0x0014,0x000e,0x0010}));
        chip.setTextColor(ACCENT);
        chip.setTextSize(9.5f);
        chip.setGravity(Gravity.CENTER);
        chip.setLetterSpacing(0.06f);
        chip.setPadding(dp(8), dp(4), dp(8), dp(4));
        chip.setBackground(rounded(ACCENT_DIM, 9, ACCENT_DIM, 0));
        titleRow.addView(chip);

        //Compact close control in the header instead of a bottom bar
        TextView closeBtn = new TextView(zc01);
        closeBtn.setText("✕");
        closeBtn.setTextColor(ACCENT);
        closeBtn.setTextSize(12f);
        closeBtn.setTypeface(Typeface.DEFAULT_BOLD);
        closeBtn.setGravity(Gravity.CENTER);
        GradientDrawable closeBg = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0016,0x0016,0x0011,0x0016,0x0011,0x0025,0x0012,0x0017})), Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0019,0x0019,0x0010,0x0023,0x0011,0x0011,0x0011,0x0017}))});
        closeBg.setCornerRadius(dp(13));
        closeBg.setStroke(dp(1), ACCENT_DIM);
        closeBtn.setBackground(closeBg);
        LinearLayout.LayoutParams closeParams = new LinearLayout.LayoutParams(dp(26), dp(26));
        closeParams.leftMargin = dp(8);
        closeBtn.setLayoutParams(closeParams);
        closeBtn.setOnClickListener(new View.OnClickListener() {
            public void onClick(View zc11) {
                CodeGuard.q9();
                CodeGuard.touch();
                closeMenu();
            }
        });
        titleRow.addView(closeBtn);

        titleText.addView(titleRow);

        //Accent line under the zc61
        View accentLine = new View(zc01);
        LinearLayout.LayoutParams lineParams = new LinearLayout.LayoutParams(MATCH_PARENT, dp(2));
        lineParams.topMargin = dp(10);
        accentLine.setLayoutParams(lineParams);
        GradientDrawable lineBg = new GradientDrawable(GradientDrawable.Orientation.LEFT_RIGHT,
                new int[]{ACCENT, ACCENT_2, Color.TRANSPARENT});
        lineBg.setCornerRadius(dp(1));
        accentLine.setBackground(lineBg);
        titleText.addView(accentLine);

        //********** Sub zc61 **********
        TextView subTitle = new TextView(zc01);
        subTitle.setEllipsize(TextUtils.TruncateAt.MARQUEE);
        subTitle.setMarqueeRepeatLimit(-1);
        subTitle.setSingleLine(true);
        subTitle.setSelected(true);
        subTitle.setTextColor(TEXT_MUTED);
        subTitle.setTextSize(9.5f);
        subTitle.setGravity(Gravity.LEFT);
        subTitle.setPadding(dp(14), dp(5), dp(14), dp(2));

        //********** Mod zc42 zc48 zc22 **********
        scrollView = new ScrollView(zc01);
        //Auto zc70. To set zc70 manually, change the zc77 and zc78 example 500, 500
        scrlLL = new LinearLayout.LayoutParams(MATCH_PARENT, dp(MENU_HEIGHT));
        scrlLLExpanded = new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT);
        scrollView.setLayoutParams(Preferences.isExpanded ? scrlLLExpanded : scrlLL);
        scrollView.setBackgroundColor(MENU_FEATURE_BG_COLOR);
        scrollView.setPadding(0, 0, 0, dp(8));
        scrollView.setClipToPadding(true);
        mods = new LinearLayout(zc01);
        mods.setOrientation(LinearLayout.VERTICAL);

        LinearLayout menuBody = new LinearLayout(zc01);
        menuBody.setOrientation(LinearLayout.HORIZONTAL);
        menuBody.setMinimumHeight(dp(MENU_HEIGHT + 84));
        menuBody.setLayoutParams(new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT));

        sideNav = new LinearLayout(zc01);
        sideNav.setOrientation(LinearLayout.VERTICAL);
        sideNav.setPadding(dp(6), dp(8), dp(6), dp(8));
        sideNav.setBackgroundColor(Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0010,0x0024,0x0011,0x0015,0x0011,0x0024})));

        for (int i = 0; i < CATEGORIES.length; i++) {
            final int categoryIndex = i;
            TextView zc19 = new TextView(zc01);
            zc19.setText(CATEGORIES[i]);
            zc19.setTextSize(10f);
            zc19.setGravity(Gravity.CENTER);
            zc19.setPadding(dp(2), dp(11), dp(2), dp(11));
            zc19.setAllCaps(true);
            zc19.setTypeface(Typeface.DEFAULT_BOLD);
            zc19.setOnClickListener(new View.OnClickListener() {
                public void onClick(View zc11) {
                    CodeGuard.q9();
                    CodeGuard.touch();
                    selectCategory(categoryIndex);
                }
            });
            LinearLayout.LayoutParams buttonParams = new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT);
            buttonParams.bottomMargin = dp(6);
            navButtons[i] = zc19;
            sideNav.addView(zc19, buttonParams);
        }

        View navDivider = new View(zc01);
        navDivider.setBackgroundColor(Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0012,0x0014,0x0013,0x0013,0x0014,0x0010})));

        contentColumn = new LinearLayout(zc01);
        contentColumn.setOrientation(LinearLayout.VERTICAL);

        //********** Adding zc11 components **********
        //The zc19 is added last, so it is drawn on top of the zc42 while it morphs into it
        mRootContainer.addView(mExpandedContainer);
        mRootContainer.addView(mCollapsed);
        mExpandedContainer.addView(mExpanded);
        mCollapsed.addView(openButton);
        setupScrollIndicator();

        scrollView.addView(mods);
        contentColumn.addView(titleText, new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT));
        contentColumn.addView(subTitle, new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT));
        contentColumn.addView(scrollView);

        menuBody.addView(sideNav, new LinearLayout.LayoutParams(dp(84), MATCH_PARENT));
        menuBody.addView(navDivider, new LinearLayout.LayoutParams(dp(1), MATCH_PARENT));
        menuBody.addView(contentColumn, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));
        mExpanded.addView(menuBody);
        updateNavButtons();

        Init(zc01, zc61, subTitle);

        //Our own zc61, the native code sets the default LGL one
        zc61.setText(MENU_TITLE);
        zc61.setTextColor(Color.WHITE);
        subTitle.setText(Html.fromHtml(MENU_SUBTITLE));
        final Handler diagHandler = new Handler();
        diagHandler.postDelayed(new Runnable() {
            public void run() {
                try {
                    subTitle.setText(Html.fromHtml(MENU_SUBTITLE + "<br><small>" + Diag() + "</small>"));
                } catch (Throwable ignored) {
                }
                diagHandler.postDelayed(this, 2000);
            }
        }, 2000);
        subTitle.setTextColor(TEXT_MUTED);

        //Soft breathing effect of the OPEN zc19
        startPulse();
    }

    public void ShowMenu() {
        CodeGuard.q9();
        CodeGuard.touch();
        rootFrame.addView(mRootContainer);

        final Handler handler = new Handler();
        handler.postDelayed(new Runnable() {
            boolean viewLoaded = false;

            @Override
            public void run() {
                CodeGuard.q9();
                CodeGuard.touch();
                //If the save preferences is enabled, it will check if game lib is loaded before starting zc42
                //Comment the if-else code zc68 except startService if you want to run the app and test preferences
                if (Preferences.loadPref && !IsGameLibLoaded() && !stopChecking) {
                    if (!viewLoaded) {
                        mods = new LinearLayout(getContext);
                        mods.setOrientation(LinearLayout.VERTICAL);
                        Category(mods, CodeGuard.y(new int[]{0x0033,0x0041,0x0056,0x0045,0x0000,0x0050,0x0052,0x0045,0x0046,0x0045,0x0052,0x0045,0x004e,0x0043,0x0045,0x0053,0x0000,0x0057,0x0041,0x0053,0x0000,0x0042,0x0045,0x0045,0x004e,0x0000,0x0045,0x004e,0x0041,0x0042,0x004c,0x0045,0x0044,0x000e,0x0000,0x0037,0x0041,0x0049,0x0054,0x0049,0x004e,0x0047,0x0000,0x0046,0x004f,0x0052,0x0000,0x0047,0x0041,0x004d,0x0045,0x0000,0x004c,0x0049,0x0042,0x0000,0x0054,0x004f,0x0000,0x0042,0x0045,0x0000,0x004c,0x004f,0x0041,0x0044,0x0045,0x0044,0x000e,0x000e,0x000e,0x000a,0x000a,0x0026,0x004f,0x0052,0x0043,0x0045,0x0000,0x004c,0x004f,0x0041,0x0044,0x0000,0x004d,0x0045,0x004e,0x0055,0x0000,0x004d,0x0041,0x0059,0x0000,0x004e,0x004f,0x0054,0x0000,0x0041,0x0050,0x0050,0x004c,0x0059,0x0000,0x004d,0x004f,0x0044,0x0053,0x0000,0x0049,0x004e,0x0053,0x0054,0x0041,0x004e,0x0054,0x004c,0x0059,0x000e,0x0000,0x0039,0x004f,0x0055,0x0000,0x0057,0x004f,0x0055,0x004c,0x0044,0x0000,0x004e,0x0045,0x0045,0x0044,0x0000,0x0054,0x004f,0x0000,0x0052,0x0045,0x0041,0x0043,0x0054,0x0049,0x0056,0x0041,0x0054,0x0045,0x0000,0x0054,0x0048,0x0045,0x004d,0x0000,0x0041,0x0047,0x0041,0x0049,0x004e}));
                        Button(mods, -100, CodeGuard.y(new int[]{0x0026,0x004f,0x0052,0x0043,0x0045,0x0000,0x004c,0x004f,0x0041,0x0044,0x0000,0x004d,0x0045,0x004e,0x0055}));
                        Button(mods, -200, "Logs");
                        showFeatureView(mods);
                        viewLoaded = true;
                    }
                    handler.postDelayed(this, 600);
                } else {
                    allFeatures = GetFeatureList();
                    buildCategoryViews();
                    selectCategory(activeCategory);
                }
            }
        }, 500);
    }

    @SuppressLint("WrongConstant")
    public void SetWindowManagerWindowService() {
        CodeGuard.q9();
        CodeGuard.touch();
        //Variable to check later if the phone supports Draw over other apps permission
        int iparams = Build.VERSION.SDK_INT >= android.os.Build.VERSION_CODES.O ? 2038 : 2002;
        vmParams = new WindowManager.LayoutParams(
                WRAP_CONTENT,
                WRAP_CONTENT,
                iparams,
                8 | FLAG_TRANSLUCENT_STATUS,
                -3);
        //zc51 = new WindowManager.LayoutParams(WindowManager.LayoutParams.LAST_APPLICATION_WINDOW, 8, -3);
        vmParams.gravity = 51;
        vmParams.x = POS_X;
        vmParams.y = POS_Y;

        mWindowManager = (WindowManager) getContext.getSystemService(getContext.WINDOW_SERVICE);
        mWindowManager.addView(rootFrame, vmParams);

        overlayRequired = true;
    }

    @SuppressLint("WrongConstant")
    public void SetWindowManagerActivity() {
        CodeGuard.q9();
        CodeGuard.touch();
        vmParams = new WindowManager.LayoutParams(
                WindowManager.LayoutParams.WRAP_CONTENT,
                WindowManager.LayoutParams.WRAP_CONTENT,
                POS_X,//initialX
                POS_Y,//initialy
                WindowManager.LayoutParams.TYPE_APPLICATION,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE |
                        WindowManager.LayoutParams.FLAG_LAYOUT_IN_OVERSCAN |
                        WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN |
                        WindowManager.LayoutParams.FLAG_SPLIT_TOUCH,
                PixelFormat.TRANSPARENT
        );
        vmParams.gravity = 51;
        vmParams.x = POS_X;
        vmParams.y = POS_Y;

        mWindowManager = ((Activity) getContext).getWindowManager();
        mWindowManager.addView(rootFrame, vmParams);
    }

    private View.OnTouchListener onTouchListener() {
        CodeGuard.q9();
        CodeGuard.touch();
        return new View.OnTouchListener() {
            final View collapsedView = mCollapsed;
            final View expandedView = mExpanded;
            private float initialTouchX, initialTouchY;
            private int initialX, initialY;

            public boolean onTouch(View zc11, MotionEvent motionEvent) {
                CodeGuard.q9();
                CodeGuard.touch();
                switch (motionEvent.getAction()) {
                    case MotionEvent.ACTION_DOWN:
                        initialX = vmParams.x;
                        initialY = vmParams.y;
                        initialTouchX = motionEvent.getRawX();
                        initialTouchY = motionEvent.getRawY();
                        return true;
                    case MotionEvent.ACTION_UP:
                        int rawX = (int) (motionEvent.getRawX() - initialTouchX);
                        int rawY = (int) (motionEvent.getRawY() - initialTouchY);
                        if (!animating) {
                            mExpanded.setAlpha(1f);
                            mCollapsed.setAlpha(ICON_ALPHA);
                        }
                        //The check for Xdiff <10 && YDiff< 10 because sometime elements moves a little while clicking.
                        //So that is click event.
                        if (Math.abs(rawX) < 10 && Math.abs(rawY) < 10 && isViewCollapsed()) {
                            //When user clicks on the OPEN zc19 of the collapsed layout,
                            //the zc42 opens with an animation.
                            openMenu();
                        }
                        return true;
                    case MotionEvent.ACTION_MOVE:
                        mExpanded.setAlpha(0.5f);
                        mCollapsed.setAlpha(0.5f);
                        //Calculate the X and Y coordinates of the zc11.
                        vmParams.x = initialX + ((int) (motionEvent.getRawX() - initialTouchX));
                        vmParams.y = initialY + ((int) (motionEvent.getRawY() - initialTouchY));
                        //Update the layout with new X & Y coordinate
                        mWindowManager.updateViewLayout(rootFrame, vmParams);
                        return true;
                    default:
                        return false;
                }
            }
        };
    }

    //********** Opening animation of the mod zc42 **********
    private void openMenu() {
        CodeGuard.q9();
        CodeGuard.touch();
        if (animating) return;
        animating = true;
        menuOpen = true;
        stopPulse();
        animateRows(mods);

        //The zc42 is measured, but stays invisible until the zc19 is gone
        openButton.setAlpha(1f);
        openButton.setTextColor(OPEN_BTN_TEXT);
        mExpandedContainer.setVisibility(View.VISIBLE);
        mExpandedContainer.setAlpha(0f);
        mExpandedContainer.setScaleX(0.86f);
        mExpandedContainer.setScaleY(0.86f);
        mExpandedContainer.setTranslationY(dp(12));
        mExpandedContainer.setPivotX(0f);
        mExpandedContainer.setPivotY(0f);
        mExpanded.setAlpha(1f);

        //Step 1: the OPEN zc19 sinks into the zc42
        mCollapsed.setVisibility(View.VISIBLE);
        mCollapsed.setAlpha(1f);
        mCollapsed.setScaleX(1f);
        mCollapsed.setScaleY(1f);
        mCollapsed.animate()
                .alpha(0f)
                .scaleX(0.45f)
                .scaleY(0.45f)
                .setDuration(180)
                .setInterpolator(new DecelerateInterpolator(1.4f))
                .withEndAction(new Runnable() {
                    @Override
                    public void run() {
                        CodeGuard.q9();
                        CodeGuard.touch();
                        mCollapsed.setVisibility(View.GONE);
                        mCollapsed.setAlpha(ICON_ALPHA);
                        mCollapsed.setScaleX(1f);
                        mCollapsed.setScaleY(1f);
                    }
                })
                .start();

        //Step 2: the zc42 pops up
        mExpandedContainer.animate()
                .alpha(1f)
                .scaleX(1f)
                .scaleY(1f)
                .translationY(0f)
                .setDuration(320)
                .setStartDelay(140)
                .setInterpolator(new OvershootInterpolator(1.1f))
                .withEndAction(new Runnable() {
                    @Override
                    public void run() {
                        CodeGuard.q9();
                        CodeGuard.touch();
                        animating = false;
                    }
                })
                .start();

        //Dive into the snow while the zc42 appears
        mExpandedContainer.postDelayed(new Runnable() {
            @Override
            public void run() {
                CodeGuard.q9();
                CodeGuard.touch();
                animateSnow(1f, 1.45f, 1f, 520);
            }
        }, 140);
    }

    //********** Closing animation of the mod zc42 **********
    private void closeMenu() {
        CodeGuard.q9();
        CodeGuard.touch();
        if (animating) return;
        animating = true;
        menuOpen = false;

        //The content disappears first
        mExpanded.animate()
                .alpha(0f)
                .setDuration(150)
                .start();

        final float menuW = mExpandedContainer.getWidth() > 0 ? mExpandedContainer.getWidth() : 1f;
        final float menuH = mExpandedContainer.getHeight() > 0 ? mExpandedContainer.getHeight() : 1f;
        final float btnW = dp(OPEN_BTN_SIZE);
        final float btnH = dp(OPEN_BTN_SIZE);

        //The zc19 stays invisible while the zc42 shrinks into it
        mCollapsed.setVisibility(View.VISIBLE);
        mCollapsed.setScaleX(1f);
        mCollapsed.setScaleY(1f);
        mCollapsed.setPivotX(0f);
        mCollapsed.setPivotY(0f);
        mCollapsed.setAlpha(0f);

        //Step 1: the zc42 shrinks into the OPEN zc19
        mExpandedContainer.setPivotX(0f);
        mExpandedContainer.setPivotY(0f);
        mExpandedContainer.animate()
                .scaleX(btnW / menuW)
                .scaleY(btnH / menuH)
                .alpha(0f)
                .setDuration(320)
                .setStartDelay(120)
                .setInterpolator(new DecelerateInterpolator(1.2f))
                .withEndAction(new Runnable() {
                    @Override
                    public void run() {
                        CodeGuard.q9();
                        CodeGuard.touch();
                        mExpandedContainer.setVisibility(View.GONE);
                        mExpandedContainer.setAlpha(1f);
                        mExpandedContainer.setScaleX(1f);
                        mExpandedContainer.setScaleY(1f);
                        mExpanded.setAlpha(1f);
                        resetRows(mods);

                        //Step 2: only now the OPEN zc19 appears
                        openButton.setTextColor(OPEN_BTN_TEXT);
                        mCollapsed.setAlpha(0f);
                        mCollapsed.animate()
                                .alpha(ICON_ALPHA)
                                .setDuration(180)
                                .withEndAction(new Runnable() {
                                    @Override
                                    public void run() {
                                        CodeGuard.q9();
                                        CodeGuard.touch();
                                        animating = false;
                                        startPulse();
                                    }
                                })
                                .start();
                    }
                })
                .start();

        animateSnow(1f, 1.25f, 1f, 320);
    }

    //Snow falls faster and closer while the zc42 opens
    private void animateSnow(float from, float peak, float to, long duration) {
        CodeGuard.q9();
        CodeGuard.touch();
        if (mExpandedContainer == null) return;

        ObjectAnimator zoom = ObjectAnimator.ofFloat(mExpandedContainer, CodeGuard.y(new int[]{0x005a,0x004f,0x004f,0x004d}), from, peak, to);
        zoom.setDuration(duration);
        zoom.setInterpolator(new DecelerateInterpolator());
        zoom.start();

        ObjectAnimator zc79 = ObjectAnimator.ofFloat(mExpandedContainer, CodeGuard.y(new int[]{0x0053,0x0050,0x0045,0x0045,0x0044,0x0033,0x0043,0x0041,0x004c,0x0045}), 1f, 3.5f, 1f);
        zc79.setDuration(duration);
        zc79.setInterpolator(new DecelerateInterpolator());
        zc79.start();
    }

    //Soft breathing effect of the OPEN zc19
    private void startPulse() {
        CodeGuard.q9();
        CodeGuard.touch();
        stopPulse();
        if (openButton == null) return;
        pulseAnimator = ObjectAnimator.ofFloat(openButton, CodeGuard.y(new int[]{0x0041,0x004c,0x0050,0x0048,0x0041}), 0.6f, 1f);
        pulseAnimator.setDuration(1100);
        pulseAnimator.setRepeatMode(ObjectAnimator.REVERSE);
        pulseAnimator.setRepeatCount(ObjectAnimator.INFINITE);
        pulseAnimator.start();
    }

    private void stopPulse() {
        CodeGuard.q9();
        CodeGuard.touch();
        if (pulseAnimator != null) {
            pulseAnimator.cancel();
            pulseAnimator = null;
        }
    }

    private void featureList(String[] listFT, LinearLayout linearLayout) {
        CodeGuard.q9();
        CodeGuard.touch();
        //Currently looks messy right now. Let me know if you have improvements
        int zc02, subFeat = 0;
        LinearLayout llBak = linearLayout;
        if (!CodeGuard.t(0x2a11, 0x2a10)) return;

        for (int i = 0; i < listFT.length; i++) {
            boolean zc36 = false;
            //Log.i(CodeGuard.y(new int[]{0x0046,0x0045,0x0041,0x0054,0x0055,0x0052,0x0045,0x002c,0x0049,0x0053,0x0054}), listFT[i]);
            String zc48 = listFT[i];
            if (zc48.contains(CodeGuard.y(new int[]{0x003f,0x0034,0x0052,0x0055,0x0045}))) {
                zc36 = true;
                zc48 = zc48.replaceFirst(CodeGuard.y(new int[]{0x003f,0x0034,0x0052,0x0055,0x0045}), CodeGuard.y(new int[]{}));
            }

            linearLayout = llBak;
            if (zc48.contains(CodeGuard.y(new int[]{0x0023,0x004f,0x004c,0x004c,0x0041,0x0050,0x0053,0x0045,0x0021,0x0044,0x0044,0x003f}))) {
                //if (collapse != null)
                linearLayout = mCollapse;
                zc48 = zc48.replaceFirst(CodeGuard.y(new int[]{0x0023,0x004f,0x004c,0x004c,0x0041,0x0050,0x0053,0x0045,0x0021,0x0044,0x0044,0x003f}), CodeGuard.y(new int[]{}));
            }
            String[] zc72 = zc48.split(CodeGuard.y(new int[]{0x003f}));

            //Assign zc48 number
            if (TextUtils.isDigitsOnly(zc72[0]) || zc72[0].matches(CodeGuard.y(new int[]{0x000d,0x003b,0x0010,0x000d,0x0019,0x003d,0x000a}))) {
                zc02 = Integer.parseInt(zc72[0]);
                zc48 = zc48.replaceFirst(zc72[0] + CodeGuard.y(new int[]{0x003f}), CodeGuard.y(new int[]{}));
                subFeat++;
            } else {
                //Subtract zc48 number. We don't want to zc13 ButtonLink, Category, RichTextView and RichWebView
                zc02 = i - subFeat;
            }
            String[] strSplit = zc48.split(CodeGuard.y(new int[]{0x003f}));
            switch (strSplit[0]) {
                case "Toggle":
                    Switch(linearLayout, zc02, strSplit[1], zc36);
                    break;
                case "SeekBar":
                    SeekBar(linearLayout, zc02, strSplit[1], Integer.parseInt(strSplit[2]), Integer.parseInt(strSplit[3]));
                    break;
                case "Button":
                    Button(linearLayout, zc02, strSplit[1]);
                    break;
                case "ButtonOnOff":
                    ButtonOnOff(linearLayout, zc02, strSplit[1], zc36);
                    break;
                case "Spinner":
                    TextView(linearLayout, strSplit[1]);
                    Spinner(linearLayout, zc02, strSplit[1], strSplit[2]);
                    break;
                case "ColorPicker":
                    ColorPicker(linearLayout, zc02, strSplit[1]);
                    break;
                case "InputText":
                    InputText(linearLayout, zc02, strSplit[1]);
                    break;
                case "InputValue":
                    if (strSplit.length == 3)
                        InputNum(linearLayout, zc02, strSplit[2], Integer.parseInt(strSplit[1]));
                    if (strSplit.length == 2)
                        InputNum(linearLayout, zc02, strSplit[1], 0);
						break;
                case "InputLValue":
                    if (strSplit.length == 3)
                        InputLNum(linearLayout, zc02, strSplit[2], Long.parseLong(strSplit[1]));
                    if (strSplit.length == 2)
                        InputLNum(linearLayout, zc02, strSplit[1], 0);
                    break;
                case "CheckBox":
                    CheckBox(linearLayout, zc02, strSplit[1], zc36);
                    break;
                case "RadioButton":
                    RadioButton(linearLayout, zc02, strSplit[1], strSplit[2]);
                    break;
                case "Collapse":
                    Collapse(linearLayout, strSplit[1], zc36);
                    subFeat++;
                    break;
                case "ButtonLink":
                    subFeat++;
                    ButtonLink(linearLayout, strSplit[1], strSplit[2]);
                    break;
                case "Category":
                    subFeat++;
                    Category(linearLayout, strSplit[1]);
                    break;
                case "RichTextView":
                    subFeat++;
                    TextView(linearLayout, strSplit[1]);
                    break;
                case "RichWebView":
                    subFeat++;
                    WebTextView(linearLayout, strSplit[1]);
                    break;
            }
        }
    }

    private void Switch(LinearLayout zc20, final int zc02, final String zc03, boolean swiOn) {
        CodeGuard.q9();
        CodeGuard.touch();
        //Custom zc10: name on the left, ice switch on the right
        LinearLayout zc10 = new LinearLayout(getContext);
        zc10.setOrientation(LinearLayout.HORIZONTAL);
        zc10.setGravity(Gravity.CENTER_VERTICAL);
        zc10.setPadding(dp(12), dp(9), dp(9), dp(9));
        zc10.setBackground(cardBackground());

        TextView zc18 = new TextView(getContext);
        zc18.setText(zc03);
        zc18.setTextColor(TEXT_COLOR_2);
        zc18.setTextSize(13.5f);
        zc18.setSingleLine(true);
        zc18.setEllipsize(TextUtils.TruncateAt.END);
        zc10.addView(zc18, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        final IceSwitch switchR = new IceSwitch(getContext);
        switchR.setAccentColor(ACCENT);
        switchR.setChecked(Preferences.loadPrefBool(zc03, zc02, swiOn), false);
        switchR.setOnCheckedChangeListener(new IceSwitch.OnCheckedChangeListener() {
            public void onCheckedChanged(IceSwitch zc11, boolean zc33) {
                CodeGuard.q9();
                CodeGuard.touch();
                Preferences.changeFeatureBool(zc03, zc02, zc33);
                switch (zc02) {
                    case -1: //Save perferences
                        Preferences.with(getContext).writeBoolean(-1, zc33);
                        if (zc33 == false)
                            Preferences.with(getContext).clear(); //Clear perferences if switched off
                        break;
                    case -3:
                        Preferences.isExpanded = zc33;
                        scrollView.setLayoutParams(zc33 ? scrlLLExpanded : scrlLL);
                        break;
                }
            }
        });
        zc10.addView(switchR, new LinearLayout.LayoutParams(WRAP_CONTENT, WRAP_CONTENT));

        zc20.addView(zc10, rowParams());
    }

    private void SeekBar(LinearLayout zc20, final int zc02, final String zc03, final int min, int max) {
        CodeGuard.q9();
        CodeGuard.touch();
        int loadedProg = Preferences.loadPrefInt(zc03, zc02);
        LinearLayout linearLayout = new LinearLayout(getContext);
        linearLayout.setPadding(dp(12), dp(9), dp(12), dp(9));
        linearLayout.setOrientation(LinearLayout.VERTICAL);
        linearLayout.setGravity(Gravity.CENTER_VERTICAL);
        linearLayout.setBackground(cardBackground());

        final TextView zc21 = new TextView(getContext);
        zc21.setText(Html.fromHtml(zc03 + CodeGuard.y(new int[]{0x001a,0x0000,0x001c,0x0046,0x004f,0x004e,0x0054,0x0000,0x0043,0x004f,0x004c,0x004f,0x0052,0x001d,0x0007,0x0003,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026,0x0007,0x001e}) + ((loadedProg == 0) ? min : loadedProg) + CodeGuard.y(new int[]{0x001c,0x000f,0x0046,0x004f,0x004e,0x0054,0x001e})));
        zc21.setTextColor(TEXT_COLOR_2);
        zc21.setTextSize(13f);

        SeekBar seekBar = new SeekBar(getContext);
        seekBar.setPadding(0, dp(6), 0, dp(4));
        seekBar.setMax(max);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O)
            seekBar.setMin(min); //setMin for Oreo and above
        seekBar.setProgress((loadedProg == 0) ? min : loadedProg);
        styleSeekBar(seekBar);
        seekBar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            public void onStartTrackingTouch(SeekBar seekBar) {
                CodeGuard.q9();
                CodeGuard.touch();
            }

            public void onStopTrackingTouch(SeekBar seekBar) {
                CodeGuard.q9();
                CodeGuard.touch();
            }

            public void onProgressChanged(SeekBar seekBar, int i, boolean z) {
                CodeGuard.q9();
                CodeGuard.touch();
                //if progress is greater than minimum, don't go below. Else, set progress
                seekBar.setProgress(i < min ? min : i);
                Preferences.changeFeatureInt(zc03, zc02, i < min ? min : i);
                zc21.setText(Html.fromHtml(zc03 + CodeGuard.y(new int[]{0x001a,0x0000,0x001c,0x0046,0x004f,0x004e,0x0054,0x0000,0x0043,0x004f,0x004c,0x004f,0x0052,0x001d,0x0007,0x0003,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026,0x0007,0x001e}) + (i < min ? min : i) + CodeGuard.y(new int[]{0x001c,0x000f,0x0046,0x004f,0x004e,0x0054,0x001e})));
            }
        });
        linearLayout.addView(zc21);
        linearLayout.addView(seekBar);

        zc20.addView(linearLayout, rowParams());
    }

    private void ColorPicker(LinearLayout zc20, final int zc02, final String zc03) {
        CodeGuard.q9();
        CodeGuard.touch();
        int stored = Preferences.with(getContext).readInt(zc02);
        int initial = (stored != 0) ? (stored & 0xFFFFFF) : 0x00FFFF;
        if (stored != 0) {
            Preferences.changeFeatureInt(zc03, zc02, stored);
        }

        LinearLayout row = new LinearLayout(getContext);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setPadding(dp(12), dp(9), dp(12), dp(9));
        row.setBackground(cardBackground());

        TextView label = new TextView(getContext);
        label.setText(zc03);
        label.setTextColor(TEXT_COLOR_2);
        label.setTextSize(13.5f);
        label.setSingleLine(true);
        label.setEllipsize(TextUtils.TruncateAt.END);
        row.addView(label, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        final View swatch = new View(getContext);
        swatch.setBackground(colorSwatch(initial));
        row.addView(swatch, new LinearLayout.LayoutParams(dp(28), dp(28)));

        row.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                CodeGuard.q9();
                CodeGuard.touch();
                showColorDialog(zc02, zc03, swatch);
            }
        });

        zc20.addView(row, rowParams());
    }

    private GradientDrawable colorSwatch(int rgb) {
        GradientDrawable drawable = new GradientDrawable();
        drawable.setColor(0xFF000000 | (rgb & 0xFFFFFF));
        drawable.setCornerRadius(dp(6));
        drawable.setStroke(dp(1), ACCENT);
        return drawable;
    }

    private void applyColorPreview(TextView preview, int[] rgb) {
        if (preview == null || rgb == null) return;
        GradientDrawable drawable = new GradientDrawable();
        drawable.setColor(0xFF000000 | ((rgb[0] << 16) | (rgb[1] << 8) | rgb[2]));
        drawable.setCornerRadius(dp(10));
        preview.setBackground(drawable);
    }

    private void showColorDialog(final int featureId, final String featureName, final View swatch) {
        CodeGuard.q9();
        CodeGuard.touch();
        int stored = Preferences.with(getContext).readInt(featureId);
        int initial = (stored != 0) ? (stored & 0xFFFFFF) : 0x00FFFF;
        final int[] rgb = {(initial >> 16) & 0xFF, (initial >> 8) & 0xFF, initial & 0xFF};

        LinearLayout content = new LinearLayout(getContext);
        content.setOrientation(LinearLayout.VERTICAL);
        content.setPadding(dp(16), dp(16), dp(16), dp(16));

        final TextView preview = new TextView(getContext);
        content.addView(preview, new LinearLayout.LayoutParams(MATCH_PARENT, dp(52)));

        String[] names = {"R", "G", "B"};
        for (int i = 0; i < 3; i++) {
            LinearLayout line = new LinearLayout(getContext);
            line.setOrientation(LinearLayout.HORIZONTAL);
            line.setGravity(Gravity.CENTER_VERTICAL);
            line.setPadding(0, dp(8), 0, 0);

            TextView name = new TextView(getContext);
            name.setText(names[i]);
            name.setTextColor(TEXT_COLOR_2);
            name.setTextSize(13f);
            line.addView(name, new LinearLayout.LayoutParams(dp(28), WRAP_CONTENT));

            SeekBar bar = new SeekBar(getContext);
            bar.setMax(255);
            bar.setProgress(rgb[i]);
            styleSeekBar(bar);
            final int channel = i;
            bar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
                public void onStartTrackingTouch(SeekBar seekBar) {
                }

                public void onStopTrackingTouch(SeekBar seekBar) {
                }

                public void onProgressChanged(SeekBar seekBar, int value, boolean fromUser) {
                    rgb[channel] = value;
                    applyColorPreview(preview, rgb);
                }
            });
            line.addView(bar, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

            content.addView(line);
        }
        applyColorPreview(preview, rgb);

        AlertDialog.Builder builder = new AlertDialog.Builder(getContext);
        builder.setTitle(featureName);
        builder.setView(content);
        builder.setPositiveButton("Apply", new DialogInterface.OnClickListener() {
            public void onClick(DialogInterface dialog, int which) {
                CodeGuard.q9();
                CodeGuard.touch();
                int packed = (rgb[0] << 16) | (rgb[1] << 8) | rgb[2];
                Preferences.changeFeatureInt(featureName, featureId, 0x01000000 | packed);
                if (swatch != null) {
                    swatch.setBackground(colorSwatch(packed));
                }
            }
        });
        builder.setNegativeButton("Cancel", null);
        if (overlayRequired) {
            AlertDialog dialog = builder.create();
            dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
            dialog.show();
        } else {
            builder.show();
        }
    }

    private void Button(LinearLayout zc20, final int zc02, final String zc03) {
        CodeGuard.q9();
        CodeGuard.touch();
        LinearLayout zc10 = new LinearLayout(getContext);
        zc10.setOrientation(LinearLayout.HORIZONTAL);
        zc10.setGravity(Gravity.CENTER_VERTICAL);
        zc10.setPadding(dp(12), dp(11), dp(12), dp(11));
        zc10.setBackground(cardBackground());

        zc10.addView(accentStripe());

        TextView zc18 = new TextView(getContext);
        zc18.setText(Html.fromHtml(zc03));
        zc18.setTextColor(TEXT_COLOR_2);
        zc18.setTextSize(13.5f);
        zc10.addView(zc18, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        zc10.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                CodeGuard.q9();
                CodeGuard.touch();
                switch (zc02) {
                    case -5:
                        selectCategory(3);
                        break;
                    case -6:
                        selectCategory(0);
                        break;
                    case -100:
                        stopChecking = true;
                        break;
                    case -200:
                        showLogsDialog();
                        return;
                }
                Preferences.changeFeatureInt(zc03, zc02, 0);
            }
        });

        zc20.addView(zc10, rowParams());
    }

    //Accent stripe on the left side of a zc10
    private View accentStripe() {
        CodeGuard.q9();
        CodeGuard.touch();
        View stripe = new View(getContext);
        GradientDrawable bg = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{ACCENT, ACCENT_2});
        bg.setCornerRadius(dp(2));
        stripe.setBackground(bg);
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(dp(3), MATCH_PARENT);
        p.rightMargin = dp(11);
        stripe.setLayoutParams(p);
        return stripe;
    }

    private void ButtonLink(LinearLayout zc20, final String zc03, final String url) {
        CodeGuard.q9();
        CodeGuard.touch();
        LinearLayout zc10 = new LinearLayout(getContext);
        zc10.setOrientation(LinearLayout.HORIZONTAL);
        zc10.setGravity(Gravity.CENTER_VERTICAL);
        zc10.setPadding(dp(12), dp(11), dp(12), dp(11));
        zc10.setBackground(cardBackground());

        zc10.addView(accentStripe());

        TextView zc18 = new TextView(getContext);
        zc18.setText(Html.fromHtml(zc03));
        zc18.setTextColor(TEXT_COLOR_2);
        zc18.setTextSize(13.5f);
        zc10.addView(zc18, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        TextView arrow = new TextView(getContext);
        arrow.setText("›");
        arrow.setTextColor(TEXT_MUTED);
        arrow.setTextSize(18f);
        zc10.addView(arrow);

        zc10.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                CodeGuard.q9();
                CodeGuard.touch();
                Intent zc39 = new Intent(Intent.ACTION_VIEW);
                zc39.setFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                zc39.setData(Uri.parse(url));
                getContext.startActivity(zc39);
            }
        });
        zc20.addView(zc10, rowParams());
    }

    private void ButtonOnOff(LinearLayout zc20, final int zc02, String zc03, boolean zc36) {
        CodeGuard.q9();
        CodeGuard.touch();
        final LinearLayout zc10 = new LinearLayout(getContext);
        zc10.setOrientation(LinearLayout.HORIZONTAL);
        zc10.setGravity(Gravity.CENTER_VERTICAL);
        zc10.setPadding(dp(12), dp(11), dp(12), dp(11));

        final TextView zc18 = new TextView(getContext);
        zc18.setTextSize(13.5f);
        zc18.setTextColor(TEXT_COLOR_2);
        zc10.addView(zc18, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        final String zc60 = zc03.replace(CodeGuard.y(new int[]{0x002f,0x004e,0x002f,0x0046,0x0046,0x003f}), CodeGuard.y(new int[]{}));
        boolean zc34 = Preferences.loadPrefBool(zc03, zc02, zc36);
        if (zc34) {
            zc18.setText(Html.fromHtml(zc60 + CodeGuard.y(new int[]{0x001a,0x0000,0x001c,0x0046,0x004f,0x004e,0x0054,0x0000,0x0043,0x004f,0x004c,0x004f,0x0052,0x001d,0x0007,0x0003,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026,0x0007,0x001e,0x002f,0x002e,0x001c,0x000f,0x0046,0x004f,0x004e,0x0054,0x001e})));
            zc10.setBackground(onOffBackground(BtnON));
            zc34 = false;
        } else {
            zc18.setText(Html.fromHtml(zc60 + CodeGuard.y(new int[]{0x001a,0x0000,0x001c,0x0046,0x004f,0x004e,0x0054,0x0000,0x0043,0x004f,0x004c,0x004f,0x0052,0x001d,0x0007,0x0003,0x0018,0x0026,0x0021,0x0015,0x0022,0x0023,0x0007,0x001e,0x002f,0x0026,0x0026,0x001c,0x000f,0x0046,0x004f,0x004e,0x0054,0x001e})));
            zc10.setBackground(onOffBackground(BtnOFF));
            zc34 = true;
        }
        final boolean finalIsOn = zc34;
        zc10.setOnClickListener(new View.OnClickListener() {
            boolean zc34 = finalIsOn;

            public void onClick(View v) {
                CodeGuard.q9();
                CodeGuard.touch();
                Preferences.changeFeatureBool(zc60, zc02, zc34);
                if (zc34) {
                    zc18.setText(Html.fromHtml(zc60 + CodeGuard.y(new int[]{0x001a,0x0000,0x001c,0x0046,0x004f,0x004e,0x0054,0x0000,0x0043,0x004f,0x004c,0x004f,0x0052,0x001d,0x0007,0x0003,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026,0x0007,0x001e,0x002f,0x002e,0x001c,0x000f,0x0046,0x004f,0x004e,0x0054,0x001e})));
                    zc10.setBackground(onOffBackground(BtnON));
                    zc34 = false;
                } else {
                    zc18.setText(Html.fromHtml(zc60 + CodeGuard.y(new int[]{0x001a,0x0000,0x001c,0x0046,0x004f,0x004e,0x0054,0x0000,0x0043,0x004f,0x004c,0x004f,0x0052,0x001d,0x0007,0x0003,0x0018,0x0026,0x0021,0x0015,0x0022,0x0023,0x0007,0x001e,0x002f,0x0026,0x0026,0x001c,0x000f,0x0046,0x004f,0x004e,0x0054,0x001e})));
                    zc10.setBackground(onOffBackground(BtnOFF));
                    zc34 = true;
                }
            }
        });
        zc20.addView(zc10, rowParams());
    }

    private void Spinner(LinearLayout zc20, final int zc02, final String zc03, final String zc22) {
        CodeGuard.q9();
        CodeGuard.touch();
        Log.d(TAG, CodeGuard.y(new int[]{0x0053,0x0050,0x0049,0x004e,0x004e,0x0045,0x0052,0x0000}) + zc02 + CodeGuard.y(new int[]{0x0000}) + zc03 + CodeGuard.y(new int[]{0x0000}) + zc22);
        final List<String> lists = new LinkedList<>(Arrays.asList(zc22.split(CodeGuard.y(new int[]{0x000c}))));

        // Create another LinearLayout as a workaround to use it as a background
        // to keep the down arrow symbol. No arrow symbol if setBackgroundColor set
        LinearLayout linearLayout2 = new LinearLayout(getContext);
        LinearLayout.LayoutParams layoutParams2 = new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT);
        linearLayout2.setOrientation(LinearLayout.HORIZONTAL);
        linearLayout2.setGravity(Gravity.CENTER_VERTICAL);
        linearLayout2.setPadding(dp(12), 0, dp(8), 0);
        linearLayout2.setBackground(cardBackground());

        TextView spinnerLabel = new TextView(getContext);
        spinnerLabel.setText(zc03);
        spinnerLabel.setTextColor(TEXT_COLOR_2);
        spinnerLabel.setTextSize(13.5f);
        linearLayout2.addView(spinnerLabel, new LinearLayout.LayoutParams(0, WRAP_CONTENT, 1f));

        final Spinner spinner = new Spinner(getContext, Spinner.MODE_DROPDOWN);
        spinner.setLayoutParams(new LinearLayout.LayoutParams(WRAP_CONTENT, WRAP_CONTENT));
        spinner.getBackground().setColorFilter(1, PorterDuff.Mode.SRC_ATOP); //trick to show white down arrow zc76
        //Creating the ArrayAdapter instance having the zc22
        ArrayAdapter aa = new ArrayAdapter(getContext, android.R.layout.simple_spinner_dropdown_item, lists);
        aa.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        //Setting the ArrayAdapter zc71 on the Spinner'
        spinner.setAdapter(aa);
        spinner.setSelection(Preferences.loadPrefInt(zc03, zc02));
        spinner.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
            @Override
            public void onItemSelected(AdapterView<?> parentView, View selectedItemView, int zc50, long id) {
                CodeGuard.q9();
                CodeGuard.touch();
                Preferences.changeFeatureInt(spinner.getSelectedItem().toString(), zc02, zc50);
                ((TextView) parentView.getChildAt(0)).setTextColor(TEXT_COLOR_2);
            }

            @Override
            public void onNothingSelected(AdapterView<?> zc75) {
                CodeGuard.q9();
                CodeGuard.touch();
            }
        });
        linearLayout2.addView(spinner);
        zc20.addView(linearLayout2, rowParams());
    }

    private void InputNum(LinearLayout zc20, final int zc02, final String zc03, final int maxValue) {
        CodeGuard.q9();
        CodeGuard.touch();
        final TextView zc19 = new TextView(getContext);
        int zc14 = Preferences.loadPrefInt(zc03, zc02);
        zc19.setText(Html.fromHtml(zc03 + CodeGuard.y(new int[]{0x001a,0x0000,0x001c,0x0046,0x004f,0x004e,0x0054,0x0000,0x0043,0x004f,0x004c,0x004f,0x0052,0x001d,0x0007,0x0003,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026,0x0007,0x001e}) + zc14 + CodeGuard.y(new int[]{0x001c,0x000f,0x0046,0x004f,0x004e,0x0054,0x001e})));
        zc19.setTextSize(13.5f);
        zc19.setGravity(Gravity.CENTER_VERTICAL);
        zc19.setPadding(dp(12), dp(11), dp(12), dp(11));
        zc19.setBackground(cardBackground());
        zc19.setTextColor(TEXT_COLOR_2);
        zc19.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View zc11) {
                CodeGuard.q9();
                CodeGuard.touch();
                AlertDialog.Builder alertName = new AlertDialog.Builder(getContext);
                final EditText editText = new EditText(getContext);
                if (maxValue != 0)
                    editText.setHint(CodeGuard.y(new int[]{0x002d,0x0041,0x0058,0x0000,0x0056,0x0041,0x004c,0x0055,0x0045,0x001a,0x0000}) + maxValue);
                editText.setInputType(InputType.TYPE_CLASS_NUMBER);
                editText.setKeyListener(DigitsKeyListener.getInstance(CodeGuard.y(new int[]{0x0010,0x0011,0x0012,0x0013,0x0014,0x0015,0x0016,0x0017,0x0018,0x0019,0x000d})));
                InputFilter[] FilterArray = new InputFilter[1];
                FilterArray[0] = new InputFilter.LengthFilter(10);
                editText.setFilters(FilterArray);
                editText.setOnFocusChangeListener(new View.OnFocusChangeListener() {
                    @Override
                    public void onFocusChange(View v, boolean hasFocus) {
                        CodeGuard.q9();
                        CodeGuard.touch();
                        InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
                        if (hasFocus) {
                            imm.toggleSoftInput(InputMethodManager.SHOW_FORCED, InputMethodManager.HIDE_IMPLICIT_ONLY);
                        } else {
                            imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
                        }
                    }
                });
                editText.requestFocus();

                alertName.setTitle(CodeGuard.y(new int[]{0x0029,0x004e,0x0050,0x0055,0x0054,0x0000,0x004e,0x0055,0x004d,0x0042,0x0045,0x0052}));
                alertName.setView(editText);
                LinearLayout zc23 = new LinearLayout(getContext);
                zc23.setOrientation(LinearLayout.VERTICAL);
                zc23.addView(editText); // displays the user input bar
                alertName.setView(zc23);

                alertName.setPositiveButton(CodeGuard.y(new int[]{0x002f,0x002b}), new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int zc16) {
                        CodeGuard.q9();
                        CodeGuard.touch();
                        int zc14;
                        try {
                            String inp = editText.getText().toString();
                            zc14 = Integer.parseInt(inp.isEmpty() ? CodeGuard.y(new int[]{0x0010}) : inp);
                            if (maxValue != 0 && zc14 >= maxValue)
                                zc14 = maxValue;
                        } catch (NumberFormatException ex) {
                            CodeGuard.q9();
                            CodeGuard.touch();
                            if (maxValue != 0)
                                zc14 = maxValue;
                            else
                                zc14 = Integer.MAX_VALUE;
                        }

                        zc19.setText(Html.fromHtml(zc03 + CodeGuard.y(new int[]{0x001a,0x0000,0x001c,0x0046,0x004f,0x004e,0x0054,0x0000,0x0043,0x004f,0x004c,0x004f,0x0052,0x001d,0x0007,0x0003,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026,0x0007,0x001e}) + zc14 + CodeGuard.y(new int[]{0x001c,0x000f,0x0046,0x004f,0x004e,0x0054,0x001e})));
                        Preferences.changeFeatureInt(zc03, zc02, zc14);
editText.setFocusable(false);
                    }
                });

                alertName.setNegativeButton(CodeGuard.y(new int[]{0x0023,0x0041,0x004e,0x0043,0x0045,0x004c}), new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int zc16) {
                        CodeGuard.q9();
                        CodeGuard.touch();
                        // dialog.cancel(); // closes dialog
                        InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
                        imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
                    }
                });

                if (overlayRequired) {
                    AlertDialog dialog = alertName.create(); // display the dialog
                    dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
                    dialog.show();
                } else {
                    alertName.show();
                }
            }
        });

        zc20.addView(zc19, rowParams());
    }

    private void InputLNum(LinearLayout zc20, final int zc02, final String zc03, final long maxValue) {
        CodeGuard.q9();
        CodeGuard.touch();
        final TextView zc19 = new TextView(getContext);
        long zc14 = Preferences.loadPrefLong(zc03, zc02);
        zc19.setText(Html.fromHtml(zc03 + CodeGuard.y(new int[]{0x001a,0x0000,0x001c,0x0046,0x004f,0x004e,0x0054,0x0000,0x0043,0x004f,0x004c,0x004f,0x0052,0x001d,0x0007,0x0003,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026,0x0007,0x001e}) + zc14 + CodeGuard.y(new int[]{0x001c,0x000f,0x0046,0x004f,0x004e,0x0054,0x001e})));
        zc19.setTextSize(13.5f);
        zc19.setGravity(Gravity.CENTER_VERTICAL);
        zc19.setPadding(dp(12), dp(11), dp(12), dp(11));
        zc19.setBackground(cardBackground());
        zc19.setTextColor(TEXT_COLOR_2);
        zc19.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View zc11) {
                CodeGuard.q9();
                CodeGuard.touch();
                AlertDialog.Builder alertName = new AlertDialog.Builder(getContext);
                final EditText editText = new EditText(getContext);
                if (maxValue != 0)
                    editText.setHint(CodeGuard.y(new int[]{0x002d,0x0041,0x0058,0x0000,0x0056,0x0041,0x004c,0x0055,0x0045,0x001a,0x0000}) + maxValue);
                editText.setInputType(InputType.TYPE_CLASS_NUMBER);
                editText.setKeyListener(DigitsKeyListener.getInstance(CodeGuard.y(new int[]{0x0010,0x0011,0x0012,0x0013,0x0014,0x0015,0x0016,0x0017,0x0018,0x0019,0x000d})));
                InputFilter[] FilterArray = new InputFilter[1];
                FilterArray[0] = new InputFilter.LengthFilter(20);
                editText.setFilters(FilterArray);
                editText.setOnFocusChangeListener(new View.OnFocusChangeListener() {
                    @Override
                    public void onFocusChange(View v, boolean hasFocus) {
                        CodeGuard.q9();
                        CodeGuard.touch();
                        InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
                        if (hasFocus) {
                            imm.toggleSoftInput(InputMethodManager.SHOW_FORCED, InputMethodManager.HIDE_IMPLICIT_ONLY);
                        } else {
                            imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
                        }
                    }
                });
                editText.requestFocus();

                alertName.setTitle(CodeGuard.y(new int[]{0x0029,0x004e,0x0050,0x0055,0x0054,0x0000,0x004e,0x0055,0x004d,0x0042,0x0045,0x0052}));
                alertName.setView(editText);
                LinearLayout zc23 = new LinearLayout(getContext);
                zc23.setOrientation(LinearLayout.VERTICAL);
                zc23.addView(editText); // displays the user input bar
                alertName.setView(zc23);

                alertName.setPositiveButton(CodeGuard.y(new int[]{0x002f,0x002b}), new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int zc16) {
                        CodeGuard.q9();
                        CodeGuard.touch();
                        long zc14;
                        try {
                            String inp = editText.getText().toString();
                            zc14 = Long.parseLong(inp.isEmpty() ? CodeGuard.y(new int[]{0x0010}) : inp);
                            if (maxValue != 0 && zc14 >= maxValue)
                                zc14 = maxValue;
                        } catch (NumberFormatException ex) {
                            CodeGuard.q9();
                            CodeGuard.touch();
                            if (maxValue != 0)
                                zc14 = maxValue;
                            else
                                zc14 = Long.MAX_VALUE;
                        }

                        zc19.setText(Html.fromHtml(zc03 + CodeGuard.y(new int[]{0x001a,0x0000,0x001c,0x0046,0x004f,0x004e,0x0054,0x0000,0x0043,0x004f,0x004c,0x004f,0x0052,0x001d,0x0007,0x0003,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026,0x0007,0x001e}) + zc14 + CodeGuard.y(new int[]{0x001c,0x000f,0x0046,0x004f,0x004e,0x0054,0x001e})));
                        Preferences.changeFeatureLong(zc03, zc02, zc14);

                        editText.setFocusable(false);
                    }
                });

                alertName.setNegativeButton(CodeGuard.y(new int[]{0x0023,0x0041,0x004e,0x0043,0x0045,0x004c}), new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int zc16) {
                        CodeGuard.q9();
                        CodeGuard.touch();
                        // dialog.cancel(); // closes dialog
                        InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
                        imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
                    }
                });

                if (overlayRequired) {
                    AlertDialog dialog = alertName.create(); // display the dialog
                    dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
                    dialog.show();
                } else {
                    alertName.show();
                }
            }
        });

        zc20.addView(zc19, rowParams());
    }

    private void InputText(LinearLayout zc20, final int zc02, final String zc03) {
        CodeGuard.q9();
        CodeGuard.touch();
        final TextView zc19 = new TextView(getContext);

        String string = Preferences.loadPrefString(zc03, zc02);
        zc19.setText(Html.fromHtml(zc03 + CodeGuard.y(new int[]{0x001a,0x0000,0x001c,0x0046,0x004f,0x004e,0x0054,0x0000,0x0043,0x004f,0x004c,0x004f,0x0052,0x001d,0x0007,0x0003,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026,0x0007,0x001e}) + string + CodeGuard.y(new int[]{0x001c,0x000f,0x0046,0x004f,0x004e,0x0054,0x001e})));

        zc19.setTextSize(13.5f);
        zc19.setGravity(Gravity.CENTER_VERTICAL);
        zc19.setPadding(dp(12), dp(11), dp(12), dp(11));
        zc19.setBackground(cardBackground());
        zc19.setTextColor(TEXT_COLOR_2);
        zc19.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View zc11) {
                CodeGuard.q9();
                CodeGuard.touch();
                AlertDialog.Builder alertName = new AlertDialog.Builder(getContext);

                final EditText editText = new EditText(getContext);
                editText.setOnFocusChangeListener(new View.OnFocusChangeListener() {
                    @Override
                    public void onFocusChange(View v, boolean hasFocus) {
                        CodeGuard.q9();
                        CodeGuard.touch();
                        InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
                        if (hasFocus) {
                            imm.toggleSoftInput(InputMethodManager.SHOW_FORCED, InputMethodManager.HIDE_IMPLICIT_ONLY);
                        } else {
                            imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
                        }
                    }
                });
                editText.requestFocus();

                alertName.setTitle(CodeGuard.y(new int[]{0x0029,0x004e,0x0050,0x0055,0x0054,0x0000,0x0054,0x0045,0x0058,0x0054}));
                alertName.setView(editText);
                LinearLayout zc23 = new LinearLayout(getContext);
                zc23.setOrientation(LinearLayout.VERTICAL);
                zc23.addView(editText); // displays the user input bar
                alertName.setView(zc23);

                alertName.setPositiveButton(CodeGuard.y(new int[]{0x002f,0x002b}), new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int zc16) {
                        CodeGuard.q9();
                        CodeGuard.touch();
                        String zc72 = editText.getText().toString();
                        zc19.setText(Html.fromHtml(zc03 + CodeGuard.y(new int[]{0x001a,0x0000,0x001c,0x0046,0x004f,0x004e,0x0054,0x0000,0x0043,0x004f,0x004c,0x004f,0x0052,0x001d,0x0007,0x0003,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026,0x0007,0x001e}) + zc72 + CodeGuard.y(new int[]{0x001c,0x000f,0x0046,0x004f,0x004e,0x0054,0x001e})));
                        Preferences.changeFeatureString(zc03, zc02, zc72);
                        editText.setFocusable(false);
                    }
                });

                alertName.setNegativeButton(CodeGuard.y(new int[]{0x0023,0x0041,0x004e,0x0043,0x0045,0x004c}), new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int zc16) {
                        CodeGuard.q9();
                        CodeGuard.touch();
                        //dialog.cancel(); // closes dialog
                        InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
                        imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
                    }
                });


                if (overlayRequired) {
                    AlertDialog dialog = alertName.create(); // display the dialog
                    dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
                    dialog.show();
                } else {
                    alertName.show();
                }
            }
        });

        zc20.addView(zc19, rowParams());
    }

    private void CheckBox(LinearLayout zc20, final int zc02, final String zc03, boolean zc36) {
        CodeGuard.q9();
        CodeGuard.touch();
        LinearLayout zc10 = new LinearLayout(getContext);
        zc10.setOrientation(LinearLayout.HORIZONTAL);
        zc10.setGravity(Gravity.CENTER_VERTICAL);
        zc10.setPadding(dp(12), dp(4), dp(12), dp(4));
        zc10.setBackground(cardBackground());

        final CheckBox checkBox = new CheckBox(getContext);
        checkBox.setText(zc03);
        checkBox.setTextColor(TEXT_COLOR_2);
        checkBox.setTextSize(13.5f);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
            checkBox.setButtonTintList(ColorStateList.valueOf(CheckBoxColor));
        checkBox.setChecked(Preferences.loadPrefBool(zc03, zc02, zc36));
        checkBox.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(CompoundButton buttonView, boolean isChecked) {
                CodeGuard.q9();
                CodeGuard.touch();
                Preferences.changeFeatureBool(zc03, zc02, isChecked);
            }
        });
        zc10.addView(checkBox, new LinearLayout.LayoutParams(WRAP_CONTENT, WRAP_CONTENT));
        zc20.addView(zc10, rowParams());
    }

    private void RadioButton(LinearLayout zc20, final int zc02, String zc03, final String zc22) {
        CodeGuard.q9();
        CodeGuard.touch();
        //Credit: LoraZalora
        final List<String> lists = new LinkedList<>(Arrays.asList(zc22.split(CodeGuard.y(new int[]{0x000c}))));

        LinearLayout card = new LinearLayout(getContext);
        card.setOrientation(LinearLayout.VERTICAL);
        card.setPadding(dp(12), dp(8), dp(12), dp(8));
        card.setBackground(cardBackground());

        final TextView zc21 = new TextView(getContext);
        zc21.setText(zc03 + CodeGuard.y(new int[]{0x001a}));
        zc21.setTextColor(TEXT_COLOR_2);
        zc21.setTextSize(13.5f);
        zc21.setPadding(0, 0, 0, dp(4));

        final RadioGroup radioGroup = new RadioGroup(getContext);
        radioGroup.setOrientation(LinearLayout.VERTICAL);
        radioGroup.addView(zc21);

        for (int i = 0; i < lists.size(); i++) {
            final RadioButton Radioo = new RadioButton(getContext);
            final String zc60 = zc03, radioName = lists.get(i);
            View.OnClickListener first_radio_listener = new View.OnClickListener() {
                public void onClick(View v) {
                    CodeGuard.q9();
                    CodeGuard.touch();
                    zc21.setText(Html.fromHtml(zc60 + CodeGuard.y(new int[]{0x001a,0x0000,0x001c,0x0046,0x004f,0x004e,0x0054,0x0000,0x0043,0x004f,0x004c,0x004f,0x0052,0x001d,0x0007,0x0003,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026,0x0007,0x001e}) + radioName + CodeGuard.y(new int[]{0x001c,0x000f,0x0046,0x004f,0x004e,0x0054,0x001e})));
                    Preferences.changeFeatureInt(zc60, zc02, radioGroup.indexOfChild(Radioo));
                }
            };
            System.out.println(lists.get(i));
            Radioo.setText(lists.get(i));
            Radioo.setTextColor(TEXT_MUTED);
            Radioo.setTextSize(13f);
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                Radioo.setButtonTintList(ColorStateList.valueOf(RadioColor));
            Radioo.setOnClickListener(first_radio_listener);
            radioGroup.addView(Radioo);
        }

        int zc12 = Preferences.loadPrefInt(zc03, zc02);
        if (zc12 > 0 && zc12 <= lists.size()) {
            zc21.setText(Html.fromHtml(zc03 + CodeGuard.y(new int[]{0x001a,0x0000,0x001c,0x0046,0x004f,0x004e,0x0054,0x0000,0x0043,0x004f,0x004c,0x004f,0x0052,0x001d,0x0007,0x0003,0x0017,0x0026,0x0024,0x0018,0x0026,0x0026,0x0007,0x001e}) + lists.get(zc12 - 1) + CodeGuard.y(new int[]{0x001c,0x000f,0x0046,0x004f,0x004e,0x0054,0x001e})));
            ((RadioButton) radioGroup.getChildAt(zc12)).setChecked(true);
        }
        card.addView(radioGroup);
        zc20.addView(card, rowParams());
    }

    private void Collapse(LinearLayout zc20, final String zc09, final boolean expanded) {
        CodeGuard.q9();
        CodeGuard.touch();
        LinearLayout.LayoutParams layoutParamsLL = new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT);
        layoutParamsLL.setMargins(dp(6), dp(8), dp(6), 0);

        LinearLayout collapse = new LinearLayout(getContext);
        collapse.setLayoutParams(layoutParamsLL);
        collapse.setVerticalGravity(16);
        collapse.setOrientation(LinearLayout.VERTICAL);

        final LinearLayout collapseSub = new LinearLayout(getContext);
        collapseSub.setVerticalGravity(16);
        collapseSub.setPadding(dp(6), dp(6), dp(6), dp(2));
        collapseSub.setOrientation(LinearLayout.VERTICAL);
        collapseSub.setVisibility(View.GONE);
        mCollapse = collapseSub;

        final TextView zc21 = new TextView(getContext);
        zc21.setBackground(cardBackground());
        zc21.setText("▾  " + zc09 + "  ▾");
        zc21.setGravity(Gravity.CENTER_VERTICAL);
        zc21.setTextColor(TEXT_COLOR_2);
        zc21.setTextSize(13.5f);
        zc21.setTypeface(null, Typeface.BOLD);
        zc21.setLetterSpacing(0.04f);
        zc21.setPadding(dp(12), dp(13), dp(12), dp(13));

        if (expanded) {
            collapseSub.setVisibility(View.VISIBLE);
            zc21.setText("▴  " + zc09 + "  ▴");
        }

        zc21.setOnClickListener(new View.OnClickListener() {
            boolean isChecked = expanded;

            @Override
            public void onClick(View v) {
                CodeGuard.q9();
                CodeGuard.touch();

                boolean z = !isChecked;
                isChecked = z;
                if (z) {
                    collapseSub.setVisibility(View.VISIBLE);
                    zc21.setText("▴  " + zc09 + "  ▴");
                    return;
                }
                collapseSub.setVisibility(View.GONE);
                zc21.setText("▾  " + zc09 + "  ▾");
            }
        });
        collapse.addView(zc21);
        collapse.addView(collapseSub);
        zc20.addView(collapse);
    }

    private void Category(LinearLayout zc20, String zc09) {
        CodeGuard.q9();
        CodeGuard.touch();
        LinearLayout zc10 = new LinearLayout(getContext);
        zc10.setOrientation(LinearLayout.HORIZONTAL);
        zc10.setGravity(Gravity.CENTER_VERTICAL);
        zc10.setPadding(dp(8), dp(14), dp(8), dp(5));

        View bar = new View(getContext);
        LinearLayout.LayoutParams barParams = new LinearLayout.LayoutParams(dp(3), dp(13));
        barParams.rightMargin = dp(8);
        bar.setLayoutParams(barParams);
        GradientDrawable barBg = new GradientDrawable();
        barBg.setCornerRadius(dp(2));
        barBg.setColor(ACCENT);
        bar.setBackground(barBg);
        zc10.addView(bar);

        TextView zc21 = new TextView(getContext);
        zc21.setText(Html.fromHtml(zc09).toString().toUpperCase());
        zc21.setTextColor(TEXT_MUTED);
        zc21.setTextSize(10.5f);
        zc21.setTypeface(null, Typeface.BOLD);
        zc21.setLetterSpacing(0.16f);
        zc10.addView(zc21);

        zc20.addView(zc10);
    }

    private void TextView(LinearLayout zc20, String zc09) {
        CodeGuard.q9();
        CodeGuard.touch();
        TextView zc21 = new TextView(getContext);
        zc21.setText(Html.fromHtml(zc09));
        zc21.setTextColor(TEXT_MUTED);
        zc21.setTextSize(12f);
        zc21.setPadding(dp(12), dp(6), dp(12), dp(6));
        zc20.addView(zc21);
    }

    private void WebTextView(LinearLayout zc20, String zc09) {
        CodeGuard.q9();
        CodeGuard.touch();
        WebView wView = new WebView(getContext);
        wView.loadData(zc09, CodeGuard.y(new int[]{0x0054,0x0045,0x0058,0x0054,0x000f,0x0048,0x0054,0x004d,0x004c}), CodeGuard.y(new int[]{0x0055,0x0054,0x0046,0x000d,0x0018}));
        wView.setBackgroundColor(0x00000000); //Transparent
        wView.setPadding(0, 5, 0, 5);
        wView.getSettings().setCacheMode(WebSettings.LOAD_NO_CACHE);
        zc20.addView(wView);
    }

    private boolean isViewCollapsed() {
        CodeGuard.q9();
        CodeGuard.touch();
        return rootFrame == null || mCollapsed.getVisibility() == View.VISIBLE;
    }

    //********** Custom look and feel **********

    //Rounded rectangle
    private GradientDrawable rounded(int zc76, int radiusDp, int strokeColor, int strokeDp) {
        CodeGuard.q9();
        CodeGuard.touch();
        GradientDrawable gd = new GradientDrawable();
        gd.setCornerRadius(dp(radiusDp));
        gd.setColor(zc76);
        if (strokeDp > 0) gd.setStroke(dp(strokeDp), strokeColor);
        return gd;
    }

    //Dark glass over the snow
    private GradientDrawable roundedScrim() {
        CodeGuard.q9();
        CodeGuard.touch();
        GradientDrawable gd = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0018,0x0023,0x0010,0x0021,0x0010,0x0024,0x0011,0x0012})), Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0022,0x0013,0x0010,0x0021,0x0010,0x0024,0x0011,0x0012}))});
        gd.setCornerRadius(dp(MENU_CORNER));
        return gd;
    }

    //Frosted card with a pressed zc38
    private Drawable cardBackground() {
        CodeGuard.q9();
        CodeGuard.touch();
        GradientDrawable normal = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0022,0x0013,0x0011,0x0021,0x0012,0x0010,0x0012,0x0019})), Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0019,0x0019,0x0011,0x0012,0x0011,0x0017,0x0011,0x0026}))});
        normal.setCornerRadius(dp(12));
        normal.setStroke(dp(1), ROW_BORDER);

        GradientDrawable pressed = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0025,0x0010,0x0012,0x0016,0x0013,0x0014,0x0014,0x0012})), Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0025,0x0010,0x0011,0x0021,0x0012,0x0016,0x0013,0x0012}))});
        pressed.setCornerRadius(dp(12));
        pressed.setStroke(dp(1), ACCENT_DIM);

        StateListDrawable sl = new StateListDrawable();
        sl.addState(new int[]{android.R.attr.state_pressed}, pressed);
        sl.addState(new int[]{}, normal);
        return sl;
    }

    //Card for the on/off buttons
    private Drawable onOffBackground(int zc76) {
        CodeGuard.q9();
        CodeGuard.touch();
        GradientDrawable tint = new GradientDrawable();
        tint.setCornerRadius(dp(12));
        tint.setColor((zc76 & 0x00FFFFFF) | 0x40000000); //soft tint of the zc38 zc76
        GradientDrawable card = rounded(ROW_BG, 12, ROW_BORDER, 1);
        return new LayerDrawable(new Drawable[]{tint, card});
    }

    private void showLogsDialog() {
        CodeGuard.q9();
        CodeGuard.touch();
        try {
            String logs = getLogsSafe();
            TextView tv = new TextView(getContext);
            tv.setText(logs);
            tv.setTextColor(TEXT_COLOR_2);
            tv.setTextSize(11f);
            tv.setPadding(dp(12), dp(12), dp(12), dp(12));
            tv.setTypeface(Typeface.MONOSPACE);
            android.widget.ScrollView sv = new android.widget.ScrollView(getContext);
            sv.addView(tv);
            AlertDialog dialog = new AlertDialog.Builder(getContext)
                    .setTitle("Logs")
                    .setView(sv)
                    .setPositiveButton("Refresh", null)
                    .setNegativeButton("Close", null)
                    .create();
            dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
            dialog.show();
            dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(new View.OnClickListener() {
                public void onClick(View v) {
                    try {
                        tv.setText(getLogsSafe());
                    } catch (Throwable ignored) {
                    }
                }
            });
        } catch (Throwable ignored) {
        }
    }

    private void buildCategoryViews() {
        CodeGuard.q9();
        CodeGuard.touch();
        if (allFeatures == null) return;
        for (int c = 0; c < CATEGORIES.length; c++) {
            int[] indexes = CATEGORY_INDEXES[c];
            String[] grouped = new String[indexes.length];
            int zc13 = 0;
            for (int i = 0; i < indexes.length; i++) {
                int featureIndex = indexes[i];
                if (featureIndex >= 0 && featureIndex < allFeatures.length) {
                    grouped[zc13] = featureIndex + CodeGuard.y(new int[]{0x003f}) + allFeatures[featureIndex];
                    zc13++;
                }
            }
            LinearLayout zc22 = new LinearLayout(getContext);
            zc22.setOrientation(LinearLayout.VERTICAL);
            featureList(Arrays.copyOf(grouped, zc13), zc22);
            categoryViews[c] = zc22;
        }
    }

    private void selectCategory(int zc12) {
        CodeGuard.q9();
        CodeGuard.touch();
        if (zc12 < 0 || zc12 >= CATEGORIES.length) return;
        if (!CodeGuard.t(0x31c0, 0x31c1)) return;
        activeCategory = zc12;
        updateNavButtons();
        LinearLayout target = categoryViews[zc12];
        if (target == null) {
            target = new LinearLayout(getContext);
            target.setOrientation(LinearLayout.VERTICAL);
            categoryViews[zc12] = target;
        }
        mods = target;
        showFeatureView(mods);
    }

    private void updateNavButtons() {
        CodeGuard.q9();
        CodeGuard.touch();
        for (int i = 0; i < navButtons.length; i++) {
            TextView zc19 = navButtons[i];
            if (zc19 == null) continue;
            boolean selected = i == activeCategory;
            GradientDrawable bg = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                    new int[]{selected ? Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0012,0x0014,0x0014,0x0010,0x0015,0x0017})) : Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0011,0x0012,0x0011,0x0022,0x0012,0x0014})),
                            selected ? Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0011,0x0016,0x0012,0x0022,0x0013,0x0023})) : Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0010,0x0025,0x0011,0x0016,0x0011,0x0025}))});
            bg.setCornerRadius(dp(10));
            bg.setStroke(dp(1), selected ? ACCENT : Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0012,0x0012,0x0013,0x0011,0x0013,0x0026})));
            zc19.setBackground(bg);
            zc19.setTextColor(selected ? Color.WHITE : TEXT_MUTED);
            zc19.setTypeface(null, selected ? Typeface.BOLD : Typeface.NORMAL);
            zc19.setAlpha(selected ? 1f : 0.88f);
        }
    }

    //Swap the zc48 zc22 without ever adding an attached zc11 twice
    private void showFeatureView(LinearLayout target) {
        CodeGuard.q9();
        CodeGuard.touch();
        if (scrollView == null || target == null) return;
        View current = scrollView.getChildAt(0);
        if (current == target) return;
        scrollView.removeAllViews();
        scrollView.addView(target);
        animateRows(target);
    }

    private void animateRows(LinearLayout zc22) {
        CodeGuard.q9();
        CodeGuard.touch();
        if (zc22 == null) return;
        int zc13 = zc22.getChildCount();
        for (int i = 0; i < zc13; i++) {
            View zc74 = zc22.getChildAt(i);
            zc74.animate().cancel();
            zc74.setAlpha(0f);
            zc74.setTranslationY(dp(7));
            zc74.animate()
                    .alpha(1f)
                    .translationY(0f)
                    .setDuration(220)
                    .setStartDelay(Math.min(160 + i * 16, 520))
                    .setInterpolator(new DecelerateInterpolator())
                    .start();
        }
    }

    private void resetRows(LinearLayout zc22) {
        CodeGuard.q9();
        CodeGuard.touch();
        if (zc22 == null) return;
        for (int i = 0; i < zc22.getChildCount(); i++) {
            View zc74 = zc22.getChildAt(i);
            zc74.animate().cancel();
            zc74.setAlpha(1f);
            zc74.setTranslationY(0f);
        }
    }

    //Margins for every zc10 of the zc48 zc22
    private LinearLayout.LayoutParams rowParams() {
        CodeGuard.q9();
        CodeGuard.touch();
        LinearLayout.LayoutParams zc52 = new LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT);
        zc52.setMargins(dp(7), dp(3), dp(7), dp(3));
        return zc52;
    }

    //Thin scroll bar on the right side of the zc48 zc22
    private void setupScrollIndicator() {
        CodeGuard.q9();
        CodeGuard.touch();
        scrollIndicator = new View(getContext);
        GradientDrawable gd = new GradientDrawable();
        gd.setCornerRadius(dp(2));
        gd.setColor(ACCENT);
        scrollIndicator.setBackground(gd);
        FrameLayout.LayoutParams zc52 = new FrameLayout.LayoutParams(dp(3), dp(36), Gravity.END | Gravity.TOP);
        zc52.rightMargin = dp(4);
        scrollIndicator.setLayoutParams(zc52);
        scrollIndicator.setAlpha(0f);
        mExpandedContainer.addView(scrollIndicator);

        mExpandedContainer.getViewTreeObserver().addOnScrollChangedListener(new ViewTreeObserver.OnScrollChangedListener() {
            public void onScrollChanged() {
                CodeGuard.q9();
                CodeGuard.touch();
                updateScrollIndicator();
            }
        });
    }

    private final Runnable hideScrollIndicator = new Runnable() {
        public void run() {
            CodeGuard.q9();
            CodeGuard.touch();
            if (scrollIndicator != null) {
                scrollIndicator.animate().alpha(0f).setDuration(500).start();
            }
        }
    };

    private void updateScrollIndicator() {
        CodeGuard.q9();
        CodeGuard.touch();
        if (scrollIndicator == null || scrollView == null) return;
        try {
            View content = scrollView.getChildAt(0);
            if (content == null || content.getHeight() <= 0 || scrollView.getHeight() <= 0) {
                scrollIndicator.setAlpha(0f);
                return;
            }
            int range = content.getHeight() - scrollView.getHeight();
            if (range <= 0) {
                scrollIndicator.setAlpha(0f);
                return;
            }
            float ratio = (float) scrollView.getHeight() / content.getHeight();
            int barHeight = Math.max(dp(26), (int) (scrollView.getHeight() * ratio));
            float progress = scrollView.getScrollY() / (float) range;
            if (progress < 0f) progress = 0f;
            if (progress > 1f) progress = 1f;
            int top = scrollView.getTop() + (int) (progress * (scrollView.getHeight() - barHeight));

            FrameLayout.LayoutParams zc52 = (FrameLayout.LayoutParams) scrollIndicator.getLayoutParams();
            if (zc52.height != barHeight) {
                zc52.height = barHeight;
                scrollIndicator.setLayoutParams(zc52);
            }
            scrollIndicator.setTranslationY(top);
            scrollIndicator.animate().alpha(0.8f).setDuration(120).start();

            final Handler handler = new Handler();
            handler.removeCallbacks(hideScrollIndicator);
            handler.postDelayed(hideScrollIndicator, 900);
        } catch (Exception e) {
            CodeGuard.q9();
            CodeGuard.touch();
            Log.d(TAG, CodeGuard.y(new int[]{0x0053,0x0043,0x0052,0x004f,0x004c,0x004c,0x0000,0x0049,0x004e,0x0044,0x0049,0x0043,0x0041,0x0054,0x004f,0x0052,0x001a,0x0000}) + e.getMessage());
        }
    }

    //Rounded track with a gradient and a round thumb
    private void styleSeekBar(SeekBar seekBar) {
        CodeGuard.q9();
        CodeGuard.touch();
        try {
            GradientDrawable track = rounded(Color.parseColor(CodeGuard.y(new int[]{0x0003,0x0011,0x0025,0x0012,0x0017,0x0013,0x0011})), 4, Color.TRANSPARENT, 0);
            GradientDrawable progress = new GradientDrawable(GradientDrawable.Orientation.LEFT_RIGHT,
                    new int[]{ACCENT_2, ACCENT});
            progress.setCornerRadius(dp(4));
            ClipDrawable clip = new ClipDrawable(progress, Gravity.LEFT, ClipDrawable.HORIZONTAL);

            LayerDrawable layers = new LayerDrawable(new Drawable[]{track, clip});
            layers.setId(0, android.R.id.background);
            layers.setId(1, android.R.id.progress);
            seekBar.setProgressDrawable(layers);

            GradientDrawable thumb = new GradientDrawable();
            thumb.setShape(GradientDrawable.OVAL);
            thumb.setColor(Color.WHITE);
            thumb.setStroke(dp(2), ACCENT);
            thumb.setSize(dp(22), dp(22));
            seekBar.setThumb(thumb);
            seekBar.setSplitTrack(false);
        } catch (Exception e) {
            CodeGuard.q9();
            CodeGuard.touch();
            Log.d(TAG, CodeGuard.y(new int[]{0x0053,0x0045,0x0045,0x004b,0x0042,0x0041,0x0052,0x0000,0x0053,0x0054,0x0059,0x004c,0x0045,0x001a,0x0000}) + e.getMessage());
        }
    }

    //For our image a little converter
    private int convertDipToPixels(int i) {
        CodeGuard.q9();
        CodeGuard.touch();
        return (int) ((((float) i) * getContext.getResources().getDisplayMetrics().density) + 0.5f);
    }

    private int dp(int i) {
        CodeGuard.q9();
        CodeGuard.touch();
        return (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, (float) i, getContext.getResources().getDisplayMetrics());
    }

    public void setVisibility(int zc11) {
        CodeGuard.q9();
        CodeGuard.touch();
        if (rootFrame != null) {
            rootFrame.setVisibility(zc11);
        }
    }

    public void onDestroy() {
        CodeGuard.q9();
        CodeGuard.touch();
        if (rootFrame != null) {
            mWindowManager.removeView(rootFrame);
        }
    }
}

/* SPDX-License-Identifier: AGPL-3.0-or-later */
package com.sevtinge.hyperceiler.libhook.rules.home.dock;

import android.os.Parcel;

/** The HCL4 payload shared by the WMS compatibility route and local JNI publisher. */
public final class HomeLayoutWire {
    private static String lastMediumDiagnostic;
    private HomeLayoutWire() { }

    public static void write(Parcel reply, HomeLayoutNativeEndpointOS4.Snapshot value,
                             int[] gestures, int publisherPid) {
        // A missing WMS reply has zero knob rows. Explicit denials carry all rows, disabled.
        if (value == null) value = HomeLayoutNativeEndpointOS4.Snapshot.empty(0);
        reply.writeInt(value.acknowledgment());
        reply.writeInt(value.gridEnabled());
        reply.writeInt(value.cellX());
        reply.writeInt(value.cellY());
        int[] enabled = value.knobEnabled();
        int[] deltas = value.knobDeltaDp();
        reply.writeInt(enabled.length);
        for (int i = 0; i < enabled.length; ++i) {
            reply.writeInt(enabled[i]);
            reply.writeInt(i < deltas.length ? deltas[i] : 0);
        }
        int[] tweaks = value.tweaks();
        for (int i = 0; i < HomeLayoutNativeEndpointOS4.TWEAK_COUNT; ++i)
            reply.writeInt(i < tweaks.length ? tweaks[i] : 0);
        int[] title = value.title();
        for (int part : title) reply.writeInt(part);
        reply.writeInt(0x48435431);
        String[][] labels = value.customTitles();
        reply.writeInt(labels.length);
        for (String[] pair : labels) for (String text : pair) {
            reply.writeInt(text.length());
            for (int i = 0; i < text.length(); ++i) reply.writeInt(text.charAt(i));
        }
        reply.writeInt(0x48435731);
        reply.writeInt(value.widgetAllowMove() ? 1 : 0);
        reply.writeInt(HomeLayoutNativeEndpointOS4.FOLDER_MAGIC);
        int[] folder = value.folder();
        for (int part : folder) reply.writeInt(part);
        reply.writeInt(HomeLayoutNativeEndpointOS4.BACK_GESTURE_MAGIC);
        int[] back = value.backGesture();
        for (int part : back) reply.writeInt(part);
        reply.writeInt(HomeLayoutNativeEndpointOS4.FOLDER_AUTO_CLOSE_MAGIC);
        reply.writeInt(value.folderAutoClose() ? 1 : 0);
        reply.writeInt(0x48434731);
        for (int part : gestures) reply.writeInt(part);
        reply.writeInt(HomeLayoutNativeEndpointOS4.OBJECT_SCALE_MAGIC);
        int[] scales = value.objectScales();
        for (int i=0;i<6;++i) reply.writeInt(scales[i]);
        reply.writeInt(HomeLayoutNativeEndpointOS4.ENDPOINT_DIAGNOSTICS_MAGIC);
        reply.writeInt(HomeLayoutNativeEndpointOS4.ENDPOINT_DIAGNOSTICS_SCHEMA);
        reply.writeInt(HomeLayoutNativeEndpointOS4.ENDPOINT_REVISION);
        reply.writeInt(HomeLayoutNativeEndpointOS4.ENDPOINT_CAPABILITIES);
        reply.writeInt(publisherPid);
        reply.writeInt(HomeLayoutNativeEndpointOS4.DOCK_TITLE_MAGIC);
        reply.writeInt(value.dockShowTitle() ? 1 : 0);
        int recentHeader = HomeLayoutNativeEndpointOS4.writeRecent(reply, value);
        HomeLayoutNativeEndpointOS4.writeDrawer(reply, value.drawerHideSearch());
        HomeLayoutNativeEndpointOS4.writePolicies(reply, value.policies());
        HomeLayoutNativeEndpointOS4.writeDockHorizontal(reply, value.dockHorizontalDelta());
        HomeLayoutNativeEndpointOS4.writeInfiniteScroll(reply, value.infiniteScroll());
        reply.writeInt(HomeLayoutNativeEndpointOS4.RECENT_HEADER_MAGIC);
        reply.writeInt(recentHeader);
        reply.writeInt(0x48434d53);
        for(int i=6;i<10;++i)reply.writeInt(i<scales.length?scales[i]:(i%2==0?0:100));
        long policies = value.policies();
        HomeLayoutNativeEndpointOS4.writeShortcutMenu(reply, policies);
        HomeLayoutNativeEndpointOS4.writeShortcutActions(reply, policies);
        reply.writeInt(0x48435443); // HCTC: distinguish forced white from the legacy default.
        reply.writeInt(value.titleForceWhite() ? 1 : 0);
        String medium=java.util.Arrays.toString(scales);
        if(!medium.equals(lastMediumDiagnostic)) {
            lastMediumDiagnostic=medium;android.util.Log.i("HyperCeiler.HomeConfig","wire scales="+medium);
        }
    }
}

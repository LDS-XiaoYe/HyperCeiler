/* SPDX-License-Identifier: AGPL-3.0-or-later */
package com.sevtinge.hyperceiler.libhook.rules.home;

import android.os.IBinder;
import android.os.Parcel;
import android.os.RemoteException;
import org.lsposed.hiddenapibypass.HiddenApiBypass;

public final class HyperMaxOwner {
    private HyperMaxOwner() {}

    /** Process-local signal published by HyperMax at module load, never persisted. */
    public static boolean inProcess() {
        return Boolean.getBoolean("com.hypermax.home.loaded");
    }

    /** The desktop and the settings page use the same live WMS endpoint. */
    public static boolean frameworkActive() {
        Parcel data = Parcel.obtain();
        Parcel reply = Parcel.obtain();
        try {
            IBinder window = (IBinder) HiddenApiBypass.invoke(Class.forName("android.os.ServiceManager"),
                null, "checkService", "window");
            data.writeInterfaceToken("android.view.IWindowManager");
            if (window == null || !window.transact(0x00484D58, data, reply, 0)) return false;
            reply.readException();
            return reply.readInt() == 0x484D5801;
        } catch (ReflectiveOperationException | RemoteException | RuntimeException unavailable) {
            return false;
        } finally {
            reply.recycle();
            data.recycle();
        }
    }
}

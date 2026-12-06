// Scans for BLE advertisers and logs what Connect IQ reports for each one.
//
// Two uses:
//  - Simulator: checks that the nRF52840 radio is wired up (any nearby
//    phone or sensor should show up).
//  - fenix 8: checks the reported bug where scan results come back with
//    name / service UUIDs / manufacturer data all empty (CIQQA-4641).
//    Output lands in GARMIN/APPS/LOGS/<app>.TXT if that file exists.
import Toybox.Application;
import Toybox.BluetoothLowEnergy;
import Toybox.Graphics;
import Toybox.Lang;
import Toybox.System;
import Toybox.WatchUi;

const MAX_LOGGED = 60;

class ScanDelegate extends BluetoothLowEnergy.BleDelegate {
    var results as Number = 0;
    var withName as Number = 0;
    var withServices as Number = 0;
    var scanStatus as String = "starting";

    function initialize() {
        BleDelegate.initialize();
    }

    function onScanStateChange(state as BluetoothLowEnergy.ScanState, status as BluetoothLowEnergy.Status) as Void {
        scanStatus = "state " + state + " status " + status;
        System.println("scan " + scanStatus);
        WatchUi.requestUpdate();
    }

    function onScanResults(scanResults as BluetoothLowEnergy.Iterator) as Void {
        for (var result = scanResults.next() as BluetoothLowEnergy.ScanResult?; result != null;
             result = scanResults.next() as BluetoothLowEnergy.ScanResult?) {
            results++;
            var name = result.getDeviceName();
            var services = 0;
            var uuids = result.getServiceUuids();
            for (var uuid = uuids.next(); uuid != null; uuid = uuids.next()) {
                services++;
            }
            var manufacturer = result.getManufacturerSpecificDataIterator();
            var manufacturerEntries = 0;
            for (var entry = manufacturer.next(); entry != null; entry = manufacturer.next()) {
                manufacturerEntries++;
            }
            if (name != null) {
                withName++;
            }
            if (services > 0) {
                withServices++;
            }
            if (results <= MAX_LOGGED) {
                var raw = result.getRawData();
                var nameText = (name == null ? "null" : name) as String;
                var rawText = (raw == null ? "null" : raw.size().toString() + "B") as String;
                var line = "rssi=" + result.getRssi().toString() + " name=" + nameText + " services=" +
                           services.toString() + " mfr=" + manufacturerEntries.toString() + " raw=" + rawText;
                System.println(line);
            }
        }
        WatchUi.requestUpdate();
    }
}

class ScanView extends WatchUi.View {
    private var _delegate as ScanDelegate;

    function initialize(delegate as ScanDelegate) {
        View.initialize();
        _delegate = delegate;
    }

    function onUpdate(dc as Graphics.Dc) as Void {
        dc.setColor(Graphics.COLOR_BLACK, Graphics.COLOR_BLACK);
        dc.clear();
        dc.setColor(Graphics.COLOR_WHITE, Graphics.COLOR_TRANSPARENT);
        var cx = dc.getWidth() / 2;
        var font = Graphics.FONT_SMALL;
        var line = dc.getFontHeight(font);
        var y = dc.getHeight() / 2 - 2 * line;
        dc.drawText(cx, y, font, "BLE scan", Graphics.TEXT_JUSTIFY_CENTER);
        dc.drawText(cx, y + line, font, "results " + _delegate.results, Graphics.TEXT_JUSTIFY_CENTER);
        dc.drawText(cx, y + 2 * line, font, "named " + _delegate.withName + " svc " + _delegate.withServices,
                    Graphics.TEXT_JUSTIFY_CENTER);
        dc.drawText(cx, y + 3 * line, font, _delegate.scanStatus, Graphics.TEXT_JUSTIFY_CENTER);
    }
}

class ScanApp extends Application.AppBase {
    private var _delegate as ScanDelegate;

    function initialize() {
        AppBase.initialize();
        _delegate = new ScanDelegate();
    }

    function onStart(state as Dictionary?) as Void {
        BluetoothLowEnergy.setDelegate(_delegate);
        BluetoothLowEnergy.setScanState(BluetoothLowEnergy.SCAN_STATE_SCANNING);
        System.println("ble-scan-test: scanning");
    }

    function onStop(state as Dictionary?) as Void {
        BluetoothLowEnergy.setScanState(BluetoothLowEnergy.SCAN_STATE_OFF);
    }

    function getInitialView() as [WatchUi.Views] or [WatchUi.Views, WatchUi.InputDelegates] {
        return [new ScanView(_delegate)];
    }
}

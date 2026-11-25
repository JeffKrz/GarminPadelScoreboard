// BLE connection to the scoreboard: scan, connect, subscribe to the score,
// send commands. Connect IQ allows one outstanding GATT request at a time,
// so requests go through a queue that advances on each completion callback.
import Toybox.BluetoothLowEnergy;
import Toybox.Lang;
import Toybox.System;
import Toybox.WatchUi;

class GattRequest {
    enum Kind {
        ENABLE_NOTIFY,
        READ,
        WRITE
    }

    var kind as Kind;
    var characteristic as BluetoothLowEnergy.Characteristic;
    var value as ByteArray?;

    function initialize(kind as Kind, characteristic as BluetoothLowEnergy.Characteristic, value as ByteArray?) {
        self.kind = kind;
        self.characteristic = characteristic;
        self.value = value;
    }
}

class ScoreLink extends BluetoothLowEnergy.BleDelegate {
    var status as String = "Starting";
    var score as Protocol.Score?;
    var recorder as MatchRecorder?;

    private var _device as BluetoothLowEnergy.Device?;
    private var _command as BluetoothLowEnergy.Characteristic?;
    private var _state as BluetoothLowEnergy.Characteristic?;
    private var _queue as Array<GattRequest> = [];
    private var _busy as Boolean = false;

    function initialize() {
        BleDelegate.initialize();
    }

    function start() as Void {
        BluetoothLowEnergy.setDelegate(self);
        try {
            BluetoothLowEnergy.registerProfile({
                :uuid => Protocol.serviceUuid(),
                :characteristics => [
                    { :uuid => Protocol.commandUuid() },
                    { :uuid => Protocol.stateUuid(), :descriptors => [BluetoothLowEnergy.cccdUuid()] }
                ]
            });
        } catch (e) {
            setStatus("Profile error");
            System.println("registerProfile failed: " + e.getErrorMessage());
        }
    }

    function stop() as Void {
        BluetoothLowEnergy.setScanState(BluetoothLowEnergy.SCAN_STATE_OFF);
        var device = _device;
        if (device != null) {
            BluetoothLowEnergy.unpairDevice(device);
        }
        _device = null;
    }

    function isConnected() as Boolean {
        return _command != null;
    }

    // Queues a command for the scoreboard. Returns false when not connected.
    function send(command as Protocol.Command) as Boolean {
        var characteristic = _command;
        if (characteristic == null) {
            return false;
        }
        enqueue(new GattRequest(GattRequest.WRITE, characteristic, [command as Number]b));
        return true;
    }

    // --- BleDelegate ---------------------------------------------------------

    function onProfileRegister(uuid as BluetoothLowEnergy.Uuid, status as BluetoothLowEnergy.Status) as Void {
        System.println("profile registered, status " + status);
        if (status == BluetoothLowEnergy.STATUS_SUCCESS) {
            startScan();
        } else {
            setStatus("Profile error " + status);
        }
    }

    function onScanResults(scanResults as BluetoothLowEnergy.Iterator) as Void {
        for (var result = scanResults.next() as BluetoothLowEnergy.ScanResult?; result != null;
             result = scanResults.next() as BluetoothLowEnergy.ScanResult?) {
            if (isScoreboard(result)) {
                BluetoothLowEnergy.setScanState(BluetoothLowEnergy.SCAN_STATE_OFF);
                setStatus("Connecting");
                try {
                    _device = BluetoothLowEnergy.pairDevice(result);
                } catch (e) {
                    System.println("pairDevice failed: " + e.getErrorMessage());
                    startScan();
                }
                return;
            }
        }
    }

    function onConnectedStateChanged(device as BluetoothLowEnergy.Device, state as BluetoothLowEnergy.ConnectionState) as Void {
        resetGatt();
        if (state != BluetoothLowEnergy.CONNECTION_STATE_CONNECTED) {
            // The system reconnects to a paired device by itself.
            setStatus("Reconnecting");
            return;
        }
        var service = device.getService(Protocol.serviceUuid());
        if (service == null) {
            setStatus("No score service");
            return;
        }
        _command = service.getCharacteristic(Protocol.commandUuid());
        _state = service.getCharacteristic(Protocol.stateUuid());
        var stateCharacteristic = _state;
        if (_command == null || stateCharacteristic == null) {
            setStatus("Bad service");
            return;
        }
        setStatus("Connected");
        enqueue(new GattRequest(GattRequest.ENABLE_NOTIFY, stateCharacteristic, null));
        enqueue(new GattRequest(GattRequest.READ, stateCharacteristic, null));
    }

    function onCharacteristicChanged(characteristic as BluetoothLowEnergy.Characteristic, value as ByteArray) as Void {
        updateScore(characteristic, value);
    }

    function onCharacteristicRead(characteristic as BluetoothLowEnergy.Characteristic, status as BluetoothLowEnergy.Status, value as ByteArray) as Void {
        if (status == BluetoothLowEnergy.STATUS_SUCCESS) {
            updateScore(characteristic, value);
        }
        requestDone(status);
    }

    function onCharacteristicWrite(characteristic as BluetoothLowEnergy.Characteristic, status as BluetoothLowEnergy.Status) as Void {
        requestDone(status);
    }

    function onDescriptorWrite(descriptor as BluetoothLowEnergy.Descriptor, status as BluetoothLowEnergy.Status) as Void {
        requestDone(status);
    }

    // --- Internals -----------------------------------------------------------

    private function startScan() as Void {
        setStatus("Searching");
        BluetoothLowEnergy.setScanState(BluetoothLowEnergy.SCAN_STATE_SCANNING);
    }

    // Match on the service UUID; fall back to the advertised name in case
    // the watch reports no service UUIDs (seen on some fenix 8 firmware).
    private function isScoreboard(result as BluetoothLowEnergy.ScanResult) as Boolean {
        var wanted = Protocol.serviceUuid();
        var uuids = result.getServiceUuids();
        for (var uuid = uuids.next() as BluetoothLowEnergy.Uuid?; uuid != null;
             uuid = uuids.next() as BluetoothLowEnergy.Uuid?) {
            if (uuid.equals(wanted)) {
                return true;
            }
        }
        var name = result.getDeviceName();
        return name != null && name.find("PadLED") == 0;
    }

    private function resetGatt() as Void {
        _command = null;
        _state = null;
        _queue = [];
        _busy = false;
    }

    private function updateScore(characteristic as BluetoothLowEnergy.Characteristic, value as ByteArray) as Void {
        if (characteristic.getUuid().equals(Protocol.stateUuid())) {
            var decoded = Protocol.decode(value);
            if (decoded != null) {
                System.println("score " + decoded.pointsA + "-" + decoded.pointsB + " games " +
                               decoded.gamesA.toString() + " " + decoded.gamesB.toString());
                var previous = score;
                score = decoded;
                var matchRecorder = recorder;
                if (matchRecorder != null) {
                    matchRecorder.update(decoded);
                    // Offer to save once the match is over.
                    if (decoded.finished && (previous == null || !previous.finished) && matchRecorder.hasSession()) {
                        WatchUi.pushView(new WatchUi.Confirmation("Save activity?"),
                                         new SaveActivityDelegate(matchRecorder), WatchUi.SLIDE_UP);
                    }
                }
                WatchUi.requestUpdate();
            }
        }
    }

    private function enqueue(request as GattRequest) as Void {
        _queue.add(request);
        processQueue();
    }

    private function requestDone(status as BluetoothLowEnergy.Status) as Void {
        if (status != BluetoothLowEnergy.STATUS_SUCCESS) {
            System.println("GATT request failed, status " + status);
        }
        _busy = false;
        processQueue();
    }

    private function processQueue() as Void {
        while (!_busy && _queue.size() > 0) {
            var request = _queue[0];
            _queue = _queue.slice(1, null);
            try {
                if (request.kind == GattRequest.ENABLE_NOTIFY) {
                    var cccd = request.characteristic.getDescriptor(BluetoothLowEnergy.cccdUuid());
                    if (cccd == null) {
                        continue;
                    }
                    cccd.requestWrite([0x01, 0x00]b);
                } else if (request.kind == GattRequest.READ) {
                    request.characteristic.requestRead();
                } else {
                    request.characteristic.requestWrite(request.value as ByteArray,
                        { :writeType => BluetoothLowEnergy.WRITE_TYPE_WITH_RESPONSE });
                }
                _busy = true;
            } catch (e) {
                System.println("GATT request error: " + e.getErrorMessage());
            }
        }
    }

    private function setStatus(text as String) as Void {
        status = text;
        System.println("link: " + text);
        WatchUi.requestUpdate();
    }
}

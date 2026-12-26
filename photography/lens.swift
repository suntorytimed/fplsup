import Foundation
import ImageCaptureCore

// Sigma USB Camera Control. Position reads by default. --af runs one native AF cycle.
final class Lens: NSObject, ICDeviceBrowserDelegate, ICCameraDeviceDelegate {
    let browser = ICDeviceBrowser()
    var camera: ICCameraDevice?
    var result: Int32?
    var success = false
    var started = ProcessInfo.processInfo.systemUptime
    var samples = 0
    var opened = false
    var focusing = false
    var closing = false
    let autofocus = CommandLine.arguments.dropFirst().elementsEqual(["--af"])
    let observe = CommandLine.arguments.dropFirst().elementsEqual(["--observe"])
    var t0 = 0.0
    func deviceBrowser(_ browser: ICDeviceBrowser, didAdd device: ICDevice, moreComing: Bool) {
        guard camera == nil, device.usbVendorID == 0x1003, device.usbProductID == 0xc442,
              let c = device as? ICCameraDevice else { return }
        camera = c
        c.delegate = self
        c.requestOpenSession()
    }
    func deviceBrowser(_ browser: ICDeviceBrowser, didRemove device: ICDevice, moreGoing: Bool) {}
    func device(_ device: ICDevice, didCloseSessionWithError error: Error?) {
        if let error { print("close:",error) }
        result = success && error == nil ? 0 : 1
    }
    func didRemove(_ device: ICDevice) { if result == nil { result = 1 } }
    func device(_ device: ICDevice, didOpenSessionWithError error: Error?) {
        if let error { print(error); result = 1; return }
        request(0x9401) { ready, _, _ in
            self.opened = ready
            if ready { self.t0 = ProcessInfo.processInfo.systemUptime; self.sample() } else { self.finish() }
        }
    }
    func request(_ op: UInt16, then: @escaping (Bool,Data,Data)->Void) {
        let words: [UInt32] = [12, 1 | (UInt32(op)<<16), 1]
        let command = words.withUnsafeBytes { Data($0) }
        camera?.requestSendPTPCommand(command, outData:nil) { data, reply, error in
            let ok = error == nil && reply.count >= 12 && reply[4]==3 && reply[5]==0 &&
                reply[6]==1 && reply[7]==32
            if !ok { print(String(format:"%04x",op),reply.prefix(12) as NSData,error?.localizedDescription ?? "") }
            then(ok,data,reply)
        }
    }
    func sample() {
        request(0x9405) { ok, _, reply in
            guard !self.closing else { return }
            guard ok && reply.count>=16 else { self.finish(); return }
            let pos = reply.withUnsafeBytes { $0.loadUnaligned(fromByteOffset:12,as:UInt32.self) }
            let elapsed = self.samples == 0 ? 0 : ProcessInfo.processInfo.systemUptime-self.t0
            print(String(format:"%.6f,%u",locale:Locale(identifier:"en_US_POSIX"),elapsed,pos))
            self.samples += 1
            if self.autofocus && self.samples == 1 {
                self.t0 = ProcessInfo.processInfo.systemUptime
                self.focusing = true
                self.request(0x9413) { accepted,_,_ in
                    if accepted && !self.closing { self.sample() } else { self.finish() }
                }
            } else if (!self.observe && self.samples >= (self.autofocus ? 201 : 5)) ||
                        ProcessInfo.processInfo.systemUptime-self.t0 >= (self.observe ? 8 : 2) {
                self.success = true
                self.finish()
            } else {
                DispatchQueue.main.asyncAfter(deadline:.now()+0.01) {
                    if !self.closing { self.sample() }
                }
            }
        }
    }
    func finish() {
        if closing { return }
        closing = true
        if focusing {
            request(0x9414) { ok,_,_ in
                self.success = self.success && ok
                self.closeGimbal()
            }
        } else { closeGimbal() }
    }
    func closeGimbal() {
        if opened {
            opened=false
            request(0x9402) { ok,_,_ in
                self.success = self.success && ok
                self.camera?.requestCloseSession()
            }
        } else { camera?.requestCloseSession() }
    }
    func cameraDeviceDidRemoveAccessRestriction(_ camera: ICDevice) {}
    func cameraDeviceDidEnableAccessRestriction(_ camera: ICDevice) {}
    func cameraDevice(_ camera: ICCameraDevice, didAdd items: [ICCameraItem]) {}
    func cameraDevice(_ camera: ICCameraDevice, didRemove items: [ICCameraItem]) {}
    func cameraDevice(_ camera: ICCameraDevice, didReceiveThumbnail t: CGImage?, for item: ICCameraItem, error: Error?) {}
    func cameraDevice(_ camera: ICCameraDevice, didReceiveMetadata m: [AnyHashable:Any]?, for item: ICCameraItem, error: Error?) {}
    func cameraDevice(_ camera: ICCameraDevice, didRenameItems items: [ICCameraItem]) {}
    func cameraDeviceDidChangeCapability(_ camera: ICCameraDevice) {}
    func cameraDevice(_ camera: ICCameraDevice, didReceivePTPEvent event: Data) {}
    func deviceDidBecomeReady(withCompleteContentCatalog camera: ICCameraDevice) {}
    func cameraDevice(_ camera: ICCameraDevice, didCompleteDeleteFilesWithError error: Error?) {}
}
let lens = Lens()
if CommandLine.arguments.count > 1 && !lens.autofocus && !lens.observe {
    print("Usage: lens [--observe | --af]")
    exit(2)
}
lens.browser.delegate = lens
lens.browser.start()
while lens.result == nil && ProcessInfo.processInfo.systemUptime-lens.started<12 {
    RunLoop.current.run(until: Date(timeIntervalSinceNow:0.05))
}
if lens.result == nil && lens.opened {
    lens.finish()
    let deadline = Date(timeIntervalSinceNow:2)
    while lens.result == nil && Date()<deadline {
        RunLoop.current.run(until: Date(timeIntervalSinceNow:0.05))
    }
}
lens.browser.stop()
if lens.result == nil { print("Camera Control timed out") }
exit(lens.result ?? 1)

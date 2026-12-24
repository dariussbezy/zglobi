import AVFoundation

/// Trage esantioane din sintetizatorul nucleului. Respecta butonul de silentios
/// si nu opreste muzica altor aplicatii (categoria ambient).
final class AudioEngine: NSObject {
    private let engine = AVAudioEngine()
    private var source: AVAudioSourceNode?
    private var wanted = false

    override init() {
        super.init()
        let center = NotificationCenter.default
        center.addObserver(self, selector: #selector(restart), name: .AVAudioEngineConfigurationChange, object: engine)
        center.addObserver(self, selector: #selector(interrupted), name: AVAudioSession.interruptionNotification, object: nil)
    }

    func start() {
        wanted = true
        guard !engine.isRunning else { return }
        do {
            let session = AVAudioSession.sharedInstance()
            try session.setCategory(.ambient, mode: .default)
            try session.setActive(true)
            connect()
            try engine.start()
        } catch {
            print("Sunetul nu a pornit: \(error)")
        }
    }

    func stop() {
        wanted = false
        engine.pause()
    }

    private func connect() {
        let hardware = engine.outputNode.outputFormat(forBus: 0).sampleRate
        let rate = hardware > 0 ? hardware : 48_000
        if let source {
            if source.outputFormat(forBus: 0).sampleRate == rate { return }
            engine.detach(source)
        }
        guard let format = AVAudioFormat(standardFormatWithSampleRate: rate, channels: 1) else { return }
        let node = AVAudioSourceNode(format: format) { _, _, frames, list in
            for buffer in UnsafeMutableAudioBufferListPointer(list) {
                guard let out = buffer.mData?.assumingMemoryBound(to: Float.self) else { continue }
                zg_audio(out, Int32(frames), Float(rate))
            }
            return noErr
        }
        engine.attach(node)
        engine.connect(node, to: engine.mainMixerNode, format: format)
        source = node
    }

    @objc private func restart() {
        DispatchQueue.main.async { [weak self] in
            guard let self, self.wanted else { return }
            self.start()
        }
    }

    @objc private func interrupted(_ note: Notification) {
        guard let raw = note.userInfo?[AVAudioSessionInterruptionTypeKey] as? UInt,
              AVAudioSession.InterruptionType(rawValue: raw) == .ended
        else { return }
        restart()
    }
}

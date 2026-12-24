import UIKit

/// Leaga nucleul C++ de telefon: ecran, atingeri, vibratii, sunet si salvare.
final class GameViewController: UIViewController {
    private let store = Store()
    private let haptics = Haptics()
    private let audio = AudioEngine()
    private var link: CADisplayLink?
    private var lastTarget: CFTimeInterval = 0

    private var gameView: GameView { view as! GameView }

    override func loadView() {
        view = GameView(frame: UIScreen.main.bounds)
    }

    override func viewDidLoad() {
        super.viewDidLoad()
        let romanian = Locale.preferredLanguages.first?.hasPrefix("ro") ?? false
        zg_init(UInt32.random(in: 1...UInt32.max), romanian ? 0 : 1)
        store.load()
        gameView.prepare()
        #if DEBUG
        Demo.startIfAsked()
        #endif
    }

    // Jocul ocupa tot ecranul; gestul de jos cere doua treceri ca sa nu inchida jocul din greseala.
    override var prefersStatusBarHidden: Bool { true }
    override var preferredScreenEdgesDeferringSystemGestures: UIRectEdge { .bottom }
    override var supportedInterfaceOrientations: UIInterfaceOrientationMask { .portrait }

    func resume() {
        audio.start()
        guard link == nil else { return }
        let link = CADisplayLink(target: self, selector: #selector(tick))
        // iPhone 15 Pro: 120 Hz pe ecranul ProMotion.
        link.preferredFrameRateRange = CAFrameRateRange(minimum: 60, maximum: 120, preferred: 120)
        link.add(to: .main, forMode: .common)
        lastTarget = 0
        self.link = link
    }

    func suspend() {
        zg_pause()
        store.save()
        audio.stop()
        link?.invalidate()
        link = nil
    }

    @objc private func tick(_ link: CADisplayLink) {
        let dt = lastTarget == 0 ? link.duration : link.targetTimestamp - lastTarget
        lastTarget = link.targetTimestamp
        zg_update(Float(dt))
        haptics.drain()
        if zg_take_dirty() != 0 { store.save() }
        gameView.render()
    }
}

#if DEBUG
/// Porneste direct intr-o partida cu paharul plin; folosit de captura facuta in GitHub Actions.
enum Demo {
    static func startIfAsked() {
        guard ProcessInfo.processInfo.arguments.contains("-demo") else { return }
        zg_debug(9, 6, 0)
        zg_debug(4, 511, 0)
        zg_debug(1, 0, 0)
        let balls: [(Float, Float)] = [(8, -60), (7, 60), (6, -40), (5, 80), (4, -90), (3, 20), (2, 60), (1, -20), (0, 90), (3, -80), (1, 40)]
        for (tier, x) in balls {
            zg_debug(2, tier, x)
            for _ in 0..<84 { zg_update(1.0 / 120) }
        }
    }
}
#endif

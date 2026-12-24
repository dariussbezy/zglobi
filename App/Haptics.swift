import UIKit

/// Transforma cererile nucleului in vibratii Taptic Engine.
final class Haptics {
    private let light = UIImpactFeedbackGenerator(style: .soft)
    private let medium = UIImpactFeedbackGenerator(style: .medium)
    private let heavy = UIImpactFeedbackGenerator(style: .heavy)
    private let notice = UINotificationFeedbackGenerator()
    private let tick = UISelectionFeedbackGenerator()

    func drain() {
        while true {
            let event = Int(zg_poll_haptic())
            if event < 0 { return }
            let strength = CGFloat(event % 1000) / 100
            switch event / 1000 {
            case 0: light.impactOccurred(intensity: strength)
            case 1: medium.impactOccurred(intensity: strength)
            case 2: heavy.impactOccurred(intensity: strength)
            case 3: notice.notificationOccurred(.success)
            case 4: notice.notificationOccurred(.warning)
            default: tick.selectionChanged()
            }
        }
    }
}

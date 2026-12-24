import Foundation

/// Un singur fisier mic in Application Support: setari, recorduri si partidele neterminate.
final class Store {
    private let queue = DispatchQueue(label: "zglobi.store")
    private let url: URL? = {
        guard let folder = FileManager.default.urls(for: .applicationSupportDirectory, in: .userDomainMask).first else { return nil }
        try? FileManager.default.createDirectory(at: folder, withIntermediateDirectories: true)
        return folder.appendingPathComponent("zglobi.txt")
    }()

    func load() {
        guard let url, let data = try? Data(contentsOf: url) else { return }
        data.withUnsafeBytes { raw in
            guard let start = raw.bindMemory(to: CChar.self).baseAddress else { return }
            zg_load(start, Int32(raw.count))
        }
    }

    func save() {
        guard let url else { return }
        var buffer = [CChar](repeating: 0, count: 32 * 1024)
        let size = Int(zg_save(&buffer, Int32(buffer.count)))
        guard size > 0 else { return }
        let data = buffer.withUnsafeBytes { Data($0.prefix(size)) }
        queue.async { try? data.write(to: url, options: .atomic) }
    }
}

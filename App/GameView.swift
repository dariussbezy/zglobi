import Metal
import QuartzCore
import UIKit

/// O suprafata Metal care deseneaza lista de triunghiuri pregatita de nucleu.
final class GameView: UIView {
    override class var layerClass: AnyClass { CAMetalLayer.self }
    private var metalLayer: CAMetalLayer { layer as! CAMetalLayer }

    private static let framesInFlight = 3
    private let gate = DispatchSemaphore(value: GameView.framesInFlight)
    private var device: MTLDevice?
    private var queue: MTLCommandQueue?
    private var pipeline: MTLRenderPipelineState?
    private var atlas: MTLTexture?
    private var vertexBuffers: [MTLBuffer?] = Array(repeating: nil, count: GameView.framesInFlight)
    private var indexBuffers: [MTLBuffer?] = Array(repeating: nil, count: GameView.framesInFlight)
    private var frameIndex = 0
    private var finger: UITouch?

    override init(frame: CGRect) {
        super.init(frame: frame)
        backgroundColor = UIColor(named: "LaunchColor")
        isMultipleTouchEnabled = false
        isAccessibilityElement = true
        accessibilityTraits = .allowsDirectInteraction
        accessibilityLabel = "Zglobi"
    }

    required init?(coder: NSCoder) { fatalError("GameView se creeaza doar din cod") }

    func prepare() {
        guard let device = MTLCreateSystemDefaultDevice(), let queue = device.makeCommandQueue() else {
            assertionFailure("Metal nu e disponibil")
            return
        }
        self.device = device
        self.queue = queue
        metalLayer.device = device
        metalLayer.pixelFormat = .bgra8Unorm
        metalLayer.framebufferOnly = true
        metalLayer.isOpaque = true
        metalLayer.maximumDrawableCount = 3
        do {
            pipeline = try makePipeline(device)
        } catch {
            fatalError("Shaderul nu s-a compilat: \(error)")
        }
        atlas = makeAtlas(device)
    }

    private func makePipeline(_ device: MTLDevice) throws -> MTLRenderPipelineState {
        // Acelasi corp de shader ca in previzualizarea web, imbracat pentru Metal.
        let source = Shader.head + String(cString: zg_shader_common()) + Shader.tail
        let library = try device.makeLibrary(source: source, options: nil)
        let descriptor = MTLRenderPipelineDescriptor()
        descriptor.vertexFunction = library.makeFunction(name: "zg_vertex")
        descriptor.fragmentFunction = library.makeFunction(name: "zg_fragment")
        let target = descriptor.colorAttachments[0]!
        target.pixelFormat = .bgra8Unorm
        target.isBlendingEnabled = true  // alfa premultiplicat
        target.sourceRGBBlendFactor = .one
        target.sourceAlphaBlendFactor = .one
        target.destinationRGBBlendFactor = .oneMinusSourceAlpha
        target.destinationAlphaBlendFactor = .oneMinusSourceAlpha
        return try device.makeRenderPipelineState(descriptor: descriptor)
    }

    private func makeAtlas(_ device: MTLDevice) -> MTLTexture? {
        var width: Int32 = 0, height: Int32 = 0
        guard let pixels = zg_atlas(&width, &height) else { return nil }
        let descriptor = MTLTextureDescriptor.texture2DDescriptor(
            pixelFormat: .r8Unorm, width: Int(width), height: Int(height), mipmapped: false)
        descriptor.usage = .shaderRead
        let texture = device.makeTexture(descriptor: descriptor)
        texture?.replace(
            region: MTLRegionMake2D(0, 0, Int(width), Int(height)), mipmapLevel: 0,
            withBytes: pixels, bytesPerRow: Int(width))
        return texture
    }

    // MARK: Dimensiuni

    override func layoutSubviews() {
        super.layoutSubviews()
        resize()
    }

    override func safeAreaInsetsDidChange() {
        super.safeAreaInsetsDidChange()
        resize()
    }

    private func resize() {
        let scale = window?.screen.nativeScale ?? traitCollection.displayScale
        guard bounds.width > 0, scale > 0 else { return }
        metalLayer.contentsScale = scale
        metalLayer.drawableSize = CGSize(width: bounds.width * scale, height: bounds.height * scale)
        zg_resize(
            Float(bounds.width), Float(bounds.height),
            Float(max(safeAreaInsets.top, 14)), Float(max(safeAreaInsets.bottom, 10)))
    }

    // MARK: Desen

    func render() {
        guard let device, let queue, let pipeline, let atlas, metalLayer.drawableSize.width > 0 else { return }
        gate.wait()
        zg_draw()
        let vertexBytes = Int(zg_vertex_count()) * MemoryLayout<ZGVertex>.stride
        let indexCount = Int(zg_index_count())
        let indexBytes = indexCount * MemoryLayout<UInt32>.stride
        guard indexCount > 0,
              let vertices = fill(&vertexBuffers[frameIndex], zg_vertices(), vertexBytes, device),
              let indices = fill(&indexBuffers[frameIndex], zg_indices(), indexBytes, device),
              let drawable = metalLayer.nextDrawable(),
              let commands = queue.makeCommandBuffer()
        else {
            gate.signal()
            return
        }
        let pass = MTLRenderPassDescriptor()
        pass.colorAttachments[0].texture = drawable.texture
        pass.colorAttachments[0].loadAction = .dontCare  // fundalul acopera tot ecranul
        pass.colorAttachments[0].storeAction = .store
        guard let encoder = commands.makeRenderCommandEncoder(descriptor: pass) else {
            gate.signal()
            return
        }
        var viewport = SIMD2<Float>(Float(bounds.width), Float(bounds.height))
        encoder.setRenderPipelineState(pipeline)
        encoder.setVertexBuffer(vertices, offset: 0, index: 0)
        encoder.setVertexBytes(&viewport, length: MemoryLayout<SIMD2<Float>>.size, index: 1)
        encoder.setFragmentTexture(atlas, index: 0)
        encoder.drawIndexedPrimitives(
            type: .triangle, indexCount: indexCount, indexType: .uint32, indexBuffer: indices, indexBufferOffset: 0)
        encoder.endEncoding()
        commands.present(drawable)
        commands.addCompletedHandler { [gate] _ in gate.signal() }
        commands.commit()
        frameIndex = (frameIndex + 1) % GameView.framesInFlight
    }

    private func fill(_ buffer: inout MTLBuffer?, _ data: UnsafeRawPointer?, _ size: Int, _ device: MTLDevice) -> MTLBuffer? {
        guard let data, size > 0 else { return nil }
        if buffer == nil || buffer!.length < size {
            buffer = device.makeBuffer(length: max(size * 3 / 2, 256 * 1024), options: .storageModeShared)
        }
        buffer?.contents().copyMemory(from: data, byteCount: size)
        return buffer
    }

    // MARK: Atingeri

    override func touchesBegan(_ touches: Set<UITouch>, with event: UIEvent?) {
        guard finger == nil, let touch = touches.first else { return }
        finger = touch
        send(ZG_TOUCH_DOWN, touch)
    }

    override func touchesMoved(_ touches: Set<UITouch>, with event: UIEvent?) {
        if let finger, touches.contains(finger) { send(ZG_TOUCH_MOVE, finger) }
    }

    override func touchesEnded(_ touches: Set<UITouch>, with event: UIEvent?) {
        guard let touch = finger, touches.contains(touch) else { return }
        finger = nil
        send(ZG_TOUCH_UP, touch)
    }

    override func touchesCancelled(_ touches: Set<UITouch>, with event: UIEvent?) {
        guard let touch = finger, touches.contains(touch) else { return }
        finger = nil
        send(ZG_TOUCH_CANCEL, touch)
    }

    private func send<Phase: BinaryInteger>(_ phase: Phase, _ touch: UITouch) {
        let point = touch.location(in: self)
        zg_touch(Int32(phase), Float(point.x), Float(point.y))
    }
}

private enum Shader {
    static let head = """
    #include <metal_stdlib>
    using namespace metal;
    typedef float2 vec2;
    typedef float3 vec3;
    typedef float4 vec4;

    """

    static let tail = """

    struct ZGIn {
        packed_float2 pos;
        packed_float2 uv;
        packed_float4 prm;
        float mode;
        uint col;
        uint col2;
        float pad;
    };
    struct ZGOut {
        float4 pos [[position]];
        float2 uv;
        float4 prm [[flat]];
        float mode [[flat]];
        float4 col;
        float4 col2;
    };
    vertex ZGOut zg_vertex(uint id [[vertex_id]],
                           const device ZGIn *list [[buffer(0)]],
                           constant float2 &view [[buffer(1)]]) {
        ZGIn v = list[id];
        ZGOut o;
        float2 p = float2(v.pos) / view;
        o.pos = float4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0);
        o.uv = float2(v.uv);
        o.prm = float4(v.prm);
        o.mode = v.mode;
        o.col = unpack_unorm4x8_to_float(v.col);
        o.col2 = unpack_unorm4x8_to_float(v.col2);
        return o;
    }
    fragment float4 zg_fragment(ZGOut in [[stage_in]], texture2d<float> atlas [[texture(0)]]) {
        constexpr sampler smp(filter::linear, address::clamp_to_edge);
        float texel = atlas.sample(smp, in.uv).r;
        return zg_shade(in.uv, in.col, in.col2, in.prm, in.mode, texel);
    }
    """
}

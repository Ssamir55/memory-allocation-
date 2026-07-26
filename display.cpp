#include <iostream>
#include<memory>
#include<vector>
#include<string>

// Represents a calibration mapping (shared by multiple parts).
struct CalibrationModel {
    std::string name;
    explicit CalibrationModel(std::string n) : name(std::move(n)) {}
};

// Represents one processed frame (unique owner of its pixel buffer).
struct FrameResult {
    int width = 0;
    int height = 0;
    std::unique_ptr<uint8_t[]> pixels; // heap buffer owned safely

    FrameResult(int w, int h)
        : width(w), height(h), pixels(std::make_unique<uint8_t[]>(w * h)) {}
};

// Camera generates frames (no dynamic ownership needed for this demo).
struct Camera {
    std::vector<uint8_t> captureRawFrame(int w, int h) {
        std::vector<uint8_t> raw(w * h);
        // Fill with pretend sensor values
        for (int i = 0; i < w * h; i++) raw[i] = (uint8_t)(i % 255);
        return raw;
    }
};


// Processor uses calibration and produces results.
// It owns intermediate buffers via unique_ptr.
struct Processor : public std::enable_shared_from_this<Processor> {
    std::shared_ptr<CalibrationModel> calib; // shared ownership

    explicit Processor(std::shared_ptr<CalibrationModel> c) : calib(std::move(c)) {}

    FrameResult processFrame(const std::vector<uint8_t>& raw, int w, int h) {
        FrameResult result(w, h); // unique_ptr buffers created here safely

        // Pretend we apply calibration:
        // (This is where you'd use calib->name or calibration coefficients.)
        std::cout << "Processing with calibration: " << calib->name << "\n";

        // Pretend defect detection / enhancement:
        for (int i = 0; i < w * h; i++) {
            // simple fake transform
            result.pixels[i] = (uint8_t)((raw[i] + 10) % 256);
        }
        return result; // safe move/return
    }
};


// UI holds a non-owning reference to the processor to avoid ownership cycles.
struct DisplayUI {
    std::weak_ptr<Processor> processor; // non-owning back reference

    void renderLatest() {
        if (auto p = processor.lock()) { // safe: checks if processor still exists
            std::cout << "UI rendering using processor + calibration.\n";
            // In a real app, you'd get the latest FrameResult from the processor.
        } else {
            std::cout << "Processor no longer exists; UI can’t render.\n";
        }
    }
};

int main(){
    Camera cam;

    // Shared calibration model used by multiple processors.
    auto sharedCalib = std::make_shared<CalibrationModel>("Lens_1_Astig_Comp");

    // Processor owned by shared_ptr (so UI can reference it weakly).
    auto proc = std::make_shared<Processor>(sharedCalib);

    // UI references processor without owning it.
    DisplayUI ui;
    ui.processor = proc;

    int w = 640, h = 480;

    // Capture -> Process -> Render
    auto raw = cam.captureRawFrame(w, h);

    // FrameResult uses unique_ptr internally (no manual delete needed).
    auto result = proc->processFrame(raw, w, h);

    // Use result pixels (pretend)
    std::cout << "Result pixel[0] = " << (int)result.pixels[0] << "\n";

    // Render UI (checks processor still alive)
    ui.renderLatest();

    // Simulate processor lifetime ending:
    proc.reset(); // Processor destroyed when last shared_ptr is gone.

    ui.renderLatest(); // safe: weak_ptr detects expired processor

    return 0;

}
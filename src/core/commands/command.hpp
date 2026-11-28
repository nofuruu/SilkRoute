#pragma once
// Interface perintah undo/redo. Tanpa dependensi GUI.
namespace sr {

class Command {
public:
    virtual ~Command() = default;
    // false = perintah tidak boleh dijalankan (mis. perpindahan ilegal).
    virtual bool valid() const { return true; }
    // Catatan: `do` adalah keyword C++, jadi aksi diberi nama `apply`.
    virtual void apply() = 0;
    virtual void undo() = 0;
};

} // namespace sr

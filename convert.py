from pathlib import Path
from PIL import Image, UnidentifiedImageError

valid_yes = {"yes", "y", "true", "t", "1"}
valid_no  = {"no", "n", "false", "f", "0"}

directory = Path(__file__).resolve().parent


def get_boolean_input(prompt):
    while True:
        answer = input(prompt).strip().lower()
        if answer in valid_yes:
            return True
        if answer in valid_no:
            return False
        print("Invalid input. Please enter yes or no.")


def save_ppm_p6(image: Image.Image, destination: Path):
    """Write a binary P6 PPM with no header comments (safe for strict readers)."""
    rgb = image.convert("RGB")
    with open(destination, "wb") as f:
        f.write(b"P6\n%d %d\n255\n" % rgb.size)
        f.write(rgb.tobytes())


def main():
    convert_to_ppm = get_boolean_input(
        "Yes to convert to PPM, no to convert to PNG: "
    )

    raw = input("Input a file name to convert: ").strip()
    if not raw:
        print("Error: Filename cannot be empty.")
        return

    filename = Path(raw).stem

    use_input_directory = get_boolean_input(
        "Yes to convert from input directory, no to convert from output directory: "
    )
    folder = "input" if use_input_directory else "output"
    path = directory / "images" / folder

    if not path.is_dir():
        print(f"Error: directory {path} does not exist.")
        return

    source_extension      = ".png" if convert_to_ppm else ".ppm"
    destination_extension = ".ppm" if convert_to_ppm else ".png"

    source      = path / (filename + source_extension)
    destination = path / (filename + destination_extension)

    print(f"Converting {source.name} -> {destination.name}")
    if not source.exists():
        print(f"Error: Could not find {source}")
        return

    try:
        with Image.open(source) as src:
            if destination_extension == ".ppm":
                if src.mode == "RGBA":
                    print("Note: flattening transparency onto white for PPM.")
                    bg = Image.new("RGB", src.size, "white")
                    bg.paste(src, mask=src.getchannel("A"))
                    save_ppm_p6(bg, destination)
                else:
                    save_ppm_p6(src, destination)
            else:
                src.save(destination, format="PNG")

        print(f"Successfully converted to {destination}")

    except UnidentifiedImageError:
        print("Error: The source file is not a valid image.")
    except OSError as e:
        print(f"Image conversion failed: {e}")


if __name__ == "__main__":
    main()

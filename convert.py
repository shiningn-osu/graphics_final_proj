import os
from PIL import Image

valid_yes = {"yes", "Yes", "True", "true", "y", "Y", "t", "T", "1"}
#valid_no = {"no", "No", "False", "false", "n", "N", "f", "F", "0", "2"}

# The folder this script is in (the old __file__ + "/../" only worked on Windows)
dir = os.path.dirname(os.path.abspath(__file__))

def main():

    print("Yes to convert to PPM, no to convert to PNG")
    b_input = input()

    print("Input a file name to convert")
    s_input = input()

    print("Yes to convert from input directory, no to convert from output directory")
    b_output = input()

    path = dir + "/images"

    if b_output in valid_yes:
        path += "/input/"
    else:
        path += "/output/"

    if(b_input in valid_yes):
        print("Converting " + s_input + ".png to PPM" )
        with Image.open(path + (s_input + ".png")) as f:
            f.save(path + (s_input + ".ppm"))
    else:
        print("Converting " + s_input + ".ppm to PNG" )
        with Image.open(path + (s_input + ".ppm")) as f:
            f.save(path + (s_input + ".png"))

main()

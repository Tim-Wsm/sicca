from sys import argv

assert len(argv) == 3, "USAGE:./convert.py INFILE OUTFILE"

with open(argv[1], mode="r") as infile:
    with open(argv[2], mode="w") as outfile:
        outfile.write(infile.readline())
        for line in infile:
            parts = line.split(",")
            outline = parts[0] + ',"' + parts[1] + '",' + parts[2] + ',' + parts[3]
            outfile.write(outline)

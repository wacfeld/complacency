import numpy as np
import matplotlib.pyplot as plt

def vary2():
    red_data = np.zeros((256, 256, 3), dtype=np.uint8)
    green_data = np.zeros((256, 256, 3), dtype=np.uint8)
    blue_data = np.zeros((256, 256, 3), dtype=np.uint8)

    for i in range(256):
        for j in range(256):
            red_data[i,j] = [255, i, j]
            green_data[i,j] = [i, 255, j]
            blue_data[i,j] = [i, j, 255]

    fig, rax = plt.subplots()
    fig, gax = plt.subplots()
    fig, bax = plt.subplots()

    rax.imshow(red_data, interpolation='nearest')
    gax.imshow(green_data, interpolation='nearest')
    bax.imshow(blue_data, interpolation='nearest')

    rax.set_axis_off()
    gax.set_axis_off()
    bax.set_axis_off()

    plt.show()

def gradient():
    rgdata = np.zeros((256, 341, 3), dtype=np.uint8)
    rbdata = np.zeros((256, 341, 3), dtype=np.uint8)
    gbdata = np.zeros((256, 341, 3), dtype=np.uint8)

    rgfig, rgax = plt.subplots()
    rbfig, rbax = plt.subplots()
    gbfig, gbax = plt.subplots()

    i = 0
    for x in range(-170, 171):
        if x < 0:
            a = 255
            b = a + x
        else:
            b = 255
            a = b - x

        for j in range(256):
            rgdata[j, i] = [a, b, j]
            rbdata[j, i] = [a, j, b]
            gbdata[j, i] = [j, a, b]
        i += 1

    rgax.imshow(rgdata, interpolation='nearest')
    rbax.imshow(rbdata, interpolation='nearest')
    gbax.imshow(gbdata, interpolation='nearest')

    rgax.set_axis_off()
    rbax.set_axis_off()
    gbax.set_axis_off()

    rgfig.tight_layout()
    rbfig.tight_layout()
    gbfig.tight_layout()

    plt.show()

def bigradient():
    rdata = np.zeros((256, 341, 3), dtype=np.uint8)
    gdata = np.zeros((256, 341, 3), dtype=np.uint8)
    bdata = np.zeros((256, 341, 3), dtype=np.uint8)

    rfig, rax = plt.subplots()
    gfig, gax = plt.subplots()
    bfig, bax = plt.subplots()

    i = 0
    for x in range(-170, 171):
        for j in range(256):
            if x < 0:
                a = 255
                b = a + x
                c = j
            elif x > 0:
                c = 255
                b = c - x
                a = j
            else:
                a = 255
                b = 255
                c = 255

            rdata[j, i] = [b, a, c]
            gdata[j, i] = [c, b, a]
            bdata[j, i] = [a, c, b]
        i += 1

    rax.imshow(rdata, interpolation='nearest')
    gax.imshow(gdata, interpolation='nearest')
    bax.imshow(bdata, interpolation='nearest')

    rax.set_axis_off()
    gax.set_axis_off()
    bax.set_axis_off()

    rfig.tight_layout()
    gfig.tight_layout()
    bfig.tight_layout()

    plt.show()

def parabola(x):
    x = np.abs(x)
    b = 102/35
    c = -51/6125
    return int(np.floor(b*x + c*x*x))

def parabola_colors():
    data = np.zeros((256, 351, 3), dtype=np.uint8)
    i = 0
    for x in range(-175, 176):
        for j in range(256):
            if x < 0:
                a = 255
                b = a + x
                c = j
            elif x > 0:
                c = 255
                b = c - x
                a = j
            else:
                a = 255
                b = 255
                c = 255

            data[j, i] = [c, b, a]
        i += 1

    gradient = np.zeros((100, 351, 3), dtype=np.uint8)
    for i in range(351):
        x = i - 175
        y = parabola(x)
        #print(y)
        gradient[:, i] = data[255-y,i]
    
    for clr in gradient[0]:
        print(f'{{{clr[2]}, {clr[1]}, {clr[0]}}},')

    plt.imshow(gradient, extent=(-175,175,0,10))
    xticks = range(-175, 180, 35)
    plt.xticks(xticks)
    plt.xlabel('Timing (ms)')
    plt.gca().axes.get_yaxis().set_visible(False)
    # plt.savefig('doc/colormap.png', bbox_inches='tight', dpi=300)
    plt.show()

# print and create a plot of the timing -> color table used in results BMPs
parabola_colors()

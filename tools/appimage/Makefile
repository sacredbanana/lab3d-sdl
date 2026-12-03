APPIMAGE_BUILDER = build/appimage-builder/appimage-builder
VERSION = $(shell cat ../../version.txt)
DIST = ../../dist

.PHONY: all clean
all: Kens-Labyrinth-$(VERSION)-x86_64.AppImage Kens-Labyrinth-$(VERSION)-i686.AppImage Kens-Labyrinth-$(VERSION)-armhf.AppImage Kens-Labyrinth-$(VERSION)-aarch64.AppImage

clean:
	rm -f *.AppImage *.zsync

$(APPIMAGE_BUILDER):
	mkdir -p build
	./download-builder.sh $@

Kens-Labyrinth-$(VERSION)-x86_64.AppImage: $(APPIMAGE_BUILDER) $(DIST)/linux_amd64/ken
	./build-appimage.sh x86_64 "$(DIST)/linux_amd64"

Kens-Labyrinth-$(VERSION)-i686.AppImage: $(APPIMAGE_BUILDER) $(DIST)/linux_386/ken
	./build-appimage.sh i686 "$(DIST)/linux_386"

Kens-Labyrinth-$(VERSION)-armhf.AppImage: $(APPIMAGE_BUILDER) $(DIST)/linux_arm_v7/ken
	./build-appimage.sh armhf "$(DIST)/linux_arm_v7"

Kens-Labyrinth-$(VERSION)-aarch64.AppImage: $(APPIMAGE_BUILDER) $(DIST)/linux_arm64/ken
	./build-appimage.sh aarch64 "$(DIST)/linux_arm64"

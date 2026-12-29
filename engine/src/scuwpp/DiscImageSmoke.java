package scuwpp;

import legend.game.unpacker.IsoReader;

import java.io.IOException;
import java.io.PrintWriter;
import java.io.StringWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.DirectoryStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardOpenOption;
import java.util.Arrays;
import java.util.Comparator;
import java.util.Locale;
import java.util.stream.Stream;

public final class DiscImageSmoke {
  private DiscImageSmoke() { }

  public static void run(final Path localState) throws IOException {
    final Path result = localState.resolve("scuwpp-disc-result.txt");
    final Path work = localState.resolve("scuwpp-disc-selftest");
    int userReaders = 0;

    try {
      deleteTree(work);
      Files.createDirectories(work);
      testRaw(work);
      testMode1Raw(work);
      testIso(work);
      testCue(work);
      testMode1Cue(work);
      testIsoCue(work);
      userReaders = scanUserImages(localState.resolve("isos"));
      Files.writeString(result, "SCUWPP-DISC-PASS synthetic=6 userReaders=" + userReaders + "\n", StandardOpenOption.CREATE, StandardOpenOption.TRUNCATE_EXISTING);
    } catch(final Throwable t) {
      final StringWriter stack = new StringWriter();
      t.printStackTrace(new PrintWriter(stack));
      Files.writeString(result, "SCUWPP-DISC-FAIL\n" + stack, StandardOpenOption.CREATE, StandardOpenOption.TRUNCATE_EXISTING);
      if(t instanceof IOException ioException) {
        throw ioException;
      }
      throw new IOException("SCUWPP disc image self-test failed", t);
    } finally {
      deleteTree(work);
    }
  }

  private static void testRaw(final Path work) throws IOException {
    final Path image = work.resolve("raw.bin");
    writeImage(image, IsoReader.SECTOR_SIZE, 24, 0);
    try(final IsoReader reader = new IsoReader(image)) {
      assertLayout(reader, IsoReader.SECTOR_SIZE, 24, 0);
      assertPvd(reader);
      assertReadSectors(reader);
    }
  }

  private static void testMode1Raw(final Path work) throws IOException {
    final Path image = work.resolve("mode1.raw");
    writeImage(image, IsoReader.SECTOR_SIZE, 16, 0);
    try(final IsoReader reader = new IsoReader(image)) {
      assertLayout(reader, IsoReader.SECTOR_SIZE, 16, 0);
      assertPvd(reader);
      assertReadSectors(reader);
    }
  }

  private static void testIso(final Path work) throws IOException {
    final Path image = work.resolve("disc.iso");
    writeImage(image, 2048, 0, 0);
    try(final IsoReader reader = new IsoReader(image)) {
      assertLayout(reader, 2048, 0, 0);
      assertPvd(reader);
      assertReadSectors(reader);
    }
  }

  private static void testCue(final Path work) throws IOException {
    final Path image = work.resolve("cue-data.bin");
    final Path cue = work.resolve("disc.cue");
    final long baseOffset = 2L * IsoReader.SECTOR_SIZE;
    writeImage(image, IsoReader.SECTOR_SIZE, 24, baseOffset);
    Files.writeString(cue, "FILE \"cue-data.bin\" BINARY\r\n  TRACK 01 MODE2/2352\r\n    INDEX 01 00:00:02\r\n", StandardCharsets.UTF_8);
    try(final IsoReader reader = new IsoReader(cue)) {
      assertLayout(reader, IsoReader.SECTOR_SIZE, 24, baseOffset);
      assertPvd(reader);
      assertReadSectors(reader);
    }
  }

  private static void testMode1Cue(final Path work) throws IOException {
    final Path image = work.resolve("mode1-cue-data.bin");
    final Path cue = work.resolve("mode1-disc.cue");
    final long baseOffset = 2L * IsoReader.SECTOR_SIZE;
    writeImage(image, IsoReader.SECTOR_SIZE, 16, baseOffset);
    Files.writeString(cue, "FILE \"mode1-cue-data.bin\" BINARY\r\n  TRACK 01 MODE1/2352\r\n    INDEX 01 00:00:02\r\n", StandardCharsets.UTF_8);
    try(final IsoReader reader = new IsoReader(cue)) {
      assertLayout(reader, IsoReader.SECTOR_SIZE, 16, baseOffset);
      assertPvd(reader);
      assertReadSectors(reader);
    }
  }

  private static void testIsoCue(final Path work) throws IOException {
    final Path image = work.resolve("iso-cue-data.bin");
    final Path cue = work.resolve("iso-disc.cue");
    writeImage(image, 2048, 0, 0);
    Files.writeString(cue, "FILE \"iso-cue-data.bin\" BINARY\r\n  TRACK 01 MODE1/2048\r\n    INDEX 01 00:00:00\r\n", StandardCharsets.UTF_8);
    try(final IsoReader reader = new IsoReader(cue)) {
      assertLayout(reader, 2048, 0, 0);
      assertPvd(reader);
      assertReadSectors(reader);
    }
  }

  private static int scanUserImages(final Path isos) {
    if(!Files.isDirectory(isos)) {
      return 0;
    }

    int readers = 0;
    try(final DirectoryStream<Path> children = Files.newDirectoryStream(isos)) {
      for(final Path child : children) {
        final String name = child.getFileName().toString().toLowerCase(Locale.ROOT);
        if(!Files.isRegularFile(child) || !(name.endsWith(".iso") || name.endsWith(".bin") || name.endsWith(".cue"))) {
          continue;
        }

        try(final IsoReader reader = new IsoReader(child)) {
          final byte[] pvd = new byte[2048];
          reader.seekSector(16);
          reader.read(pvd);
          final String id = new String(pvd, 39, 32, StandardCharsets.US_ASCII).trim();
          System.out.println("SCUWPP-DISC-USER file=" + child.getFileName() + " id=" + id + " " + reader);
          readers++;
        } catch(final Exception e) {
          System.out.println("SCUWPP-DISC-IGNORED file=" + child.getFileName() + " error=" + e.getMessage());
        }
      }
    } catch(final IOException e) {
      System.out.println("SCUWPP-DISC-USER-SCAN-FAIL error=" + e.getMessage());
    }
    return readers;
  }

  private static void writeImage(final Path path, final int sectorSize, final int dataOffset, final long baseOffset) throws IOException {
    if(baseOffset % sectorSize != 0) {
      throw new IOException("Synthetic base offset is not sector-aligned");
    }

    final int sectorCount = Math.toIntExact(baseOffset / sectorSize + 20);
    final byte[] data = new byte[Math.toIntExact((long)sectorSize * sectorCount)];
    final int patternOffset = Math.toIntExact(baseOffset + 3L * sectorSize + dataOffset);
    for(int i = 0; i < 2048; i++) {
      data[patternOffset + i] = (byte)i;
    }

    final int pvd = Math.toIntExact(baseOffset + 16L * sectorSize + dataOffset);
    data[pvd] = 1;
    putString(data, pvd + 1, 5, "CD001");
    data[pvd + 6] = 1;
    putString(data, pvd + 7, 32, "PLAYSTATION");
    putString(data, pvd + 39, 32, "SCUWPP-TEST");
    Files.write(path, data);
  }

  private static void putString(final byte[] data, final int offset, final int length, final String value) {
    Arrays.fill(data, offset, offset + length, (byte)' ');
    final byte[] bytes = value.getBytes(StandardCharsets.US_ASCII);
    System.arraycopy(bytes, 0, data, offset, Math.min(bytes.length, length));
  }

  private static void assertLayout(final IsoReader reader, final int sectorSize, final int dataOffset, final long baseOffset) throws IOException {
    check(reader.sectorSize() == sectorSize, "Unexpected sector size: " + reader);
    check(reader.dataOffset() == dataOffset, "Unexpected data offset: " + reader);
    check(reader.baseOffset() == baseOffset, "Unexpected base offset: " + reader);
    check(reader.lba >= 20, "Too few sectors: " + reader);
  }

  private static void assertPvd(final IsoReader reader) throws IOException {
    final byte[] data = new byte[2048];
    reader.seekSector(16);
    reader.read(data);
    check(data[0] == 1, "Invalid PVD type");
    check("CD001".equals(new String(data, 1, 5, StandardCharsets.US_ASCII)), "Invalid PVD signature");
    check(data[6] == 1, "Invalid PVD version");
    check("PLAYSTATION".equals(new String(data, 7, 32, StandardCharsets.US_ASCII).trim()), "Invalid PVD system");
    check("SCUWPP-TEST".equals(new String(data, 39, 32, StandardCharsets.US_ASCII).trim()), "Invalid PVD volume id");
  }

  private static void assertReadSectors(final IsoReader reader) throws IOException {
    final byte[] data = reader.readSectors(3, 2048, false);
    check(data.length == 2048, "Unexpected user data length");
    for(int i = 0; i < data.length; i++) {
      check(data[i] == (byte)i, "User data mismatch at " + i);
    }

    final byte[] raw = reader.readSectors(3, 2048, true);
    check(raw.length == reader.sectorSize(), "Unexpected raw sector length");
  }

  private static void check(final boolean condition, final String message) throws IOException {
    if(!condition) {
      throw new IOException(message);
    }
  }

  private static void deleteTree(final Path root) throws IOException {
    if(!Files.exists(root)) {
      return;
    }

    try(final Stream<Path> paths = Files.walk(root)) {
      for(final Path path : paths.sorted(Comparator.reverseOrder()).toList()) {
        Files.deleteIfExists(path);
      }
    }
  }
}

package scuwpp;

import legend.core.GameEngine;

import java.io.PrintWriter;
import java.io.StringWriter;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardOpenOption;

public final class EngineSmoke {
  private EngineSmoke() { }

  public static void main(final String[] args) {
    final Path localState = args.length == 0 ? Path.of(".").toAbsolutePath().normalize() : Path.of(args[0]).toAbsolutePath().normalize();
    final Path result = localState.resolve("scuwpp-engine-result.txt");

    try {
      System.setProperty("scuwpp.headless", "true");
      System.setProperty("log4j.skipJansi", "true");
      System.setProperty("user.dir", localState.toString());
      System.setProperty("scuwpp.logDir", localState.toString());
      System.setProperty("log4j2.configurationFile", "scuwpp-log4j2.xml");
      for(final String directory : new String[] {"isos", "files", "patches", "mods", "saves", "lang"}) {
        Files.createDirectories(localState.resolve(directory));
      }

      DiscImageSmoke.run(localState);
      Files.writeString(result, "SCUWPP-ENGINE-START\n", StandardOpenOption.CREATE, StandardOpenOption.TRUNCATE_EXISTING);
      GameEngine.start();
      Files.writeString(result, "SCUWPP-ENGINE-PASS\n", StandardOpenOption.CREATE, StandardOpenOption.APPEND);
    } catch(final Throwable t) {
      final StringWriter stack = new StringWriter();
      t.printStackTrace(new PrintWriter(stack));
      try {
        Files.writeString(result, "SCUWPP-ENGINE-FAIL\n" + stack, StandardOpenOption.CREATE, StandardOpenOption.TRUNCATE_EXISTING);
      } catch(final Throwable writeError) {
        writeError.printStackTrace();
      }
      t.printStackTrace();
      throw new RuntimeException("SCUWPP engine smoke failed", t);
    }
  }
}

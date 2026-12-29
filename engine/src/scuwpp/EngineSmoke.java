package scuwpp;

import legend.core.GameEngine;

import java.io.PrintWriter;
import java.io.StringWriter;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.nio.file.StandardOpenOption;
import java.util.stream.Stream;

public final class EngineSmoke {
  private EngineSmoke() { }

  public static void main(final String[] args) {
    final Path localState = args.length == 0 ? Path.of(".").toAbsolutePath().normalize() : Path.of(args[0]).toAbsolutePath().normalize();
    final Path result = localState.resolve("scuwpp-engine-result.txt");
    final String originalJavaHome = System.getProperty("java.home");

    try {
      final Path localJre = localState.resolve("jre");
      final int confFiles = copyJreConf(Path.of(originalJavaHome), localJre);
      initializeSecurity(localJre, originalJavaHome);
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
      writeClasspathDiagnostic(localState, confFiles, localJre);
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
    } finally {
      if(originalJavaHome != null) {
        System.setProperty("java.home", originalJavaHome);
      }
    }
  }

  private static void initializeSecurity(final Path localJre, final String originalJavaHome) throws ClassNotFoundException {
    System.setProperty("java.home", localJre.toString());
    try {
      Class.forName("java.security.Security", true, ClassLoader.getSystemClassLoader());
    } finally {
      if(originalJavaHome != null) {
        System.setProperty("java.home", originalJavaHome);
      }
    }
  }

  private static int copyJreConf(final Path sourceJre, final Path targetJre) throws java.io.IOException {
    final Path sourceConf = sourceJre.resolve("conf");
    if(!Files.isDirectory(sourceConf)) {
      throw new java.io.IOException("JRE conf directory not found: " + sourceConf);
    }
    final Path targetConf = targetJre.resolve("conf");
    final java.util.List<Path> entries;
    try(final Stream<Path> paths = Files.walk(sourceConf)) {
      entries = paths.toList();
    }
    int copied = 0;
    for(final Path source : entries) {
      final Path target = targetConf.resolve(sourceConf.relativize(source));
      if(Files.isDirectory(source)) {
        Files.createDirectories(target);
      } else {
        Files.createDirectories(target.getParent());
        Files.copy(source, target, StandardCopyOption.REPLACE_EXISTING);
        copied++;
      }
    }
    return copied;
  }

  private static void writeClasspathDiagnostic(final Path localState, final int confFiles, final Path securityJavaHome) throws java.io.IOException {
    final StringBuilder text = new StringBuilder();
    text.append("java.class.path=").append(System.getProperty("java.class.path")).append('\n');
    text.append("java.home=").append(System.getProperty("java.home")).append('\n');
    text.append("securityJavaHome=").append(securityJavaHome).append('\n');
    text.append("confFilesCopied=").append(confFiles).append('\n');
    for(final String className : new String[] {
      "org.legendofdragoon.modloader.events.Event",
      "org.apache.logging.log4j.LogManager",
      "legend.core.GameEngine"
    }) {
      try {
        Class.forName(className, false, ClassLoader.getSystemClassLoader());
        text.append("class ").append(className).append("=PASS\n");
      } catch(final Throwable t) {
        text.append("class ").append(className).append("=FAIL ").append(t).append('\n');
      }
    }
    Files.writeString(localState.resolve("engine-classpath.log"), text.toString(), StandardOpenOption.CREATE, StandardOpenOption.TRUNCATE_EXISTING);
  }
}

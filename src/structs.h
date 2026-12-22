/**
 * @file structs.h
 * @brief The structs that several files of the library share.
 */
#ifndef STRUCTS_H
#define STRUCTS_H

/**
 * A program. Its texts are copies that the console owns.
 */
struct console {

  /**
   * The program's name.
   *
   * @var char *name.
   */
  char *name;

  /**
   * The program's version.
   *
   * @var char *version.
   */
  char *version;
};

#endif // STRUCTS_H

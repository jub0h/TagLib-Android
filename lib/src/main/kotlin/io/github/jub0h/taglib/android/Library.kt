package io.github.jub0h.taglibandroid

import android.content.Context

/**
 * Class Library.
 */
class Library {

  /**
   * Performs the my name operation
   *
   * @param ctx the ctx as a [Context]
   * @return the string
   */
  fun sayMyName(ctx: Context): String {
    return ctx.getString(R.string.say_my_name)
  }
}

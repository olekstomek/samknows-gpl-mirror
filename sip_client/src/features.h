/*
 *
 * Copyright (c) 2008 - 2018, SamKnows Ltd.
 *
 */

/* ugly but we can't clash with system <features.h> */

#ifndef LIBSK_FEATURES_H
#define LIBSK_FEATURES_H

#if defined __GNUC__ && defined __GNUC_MINOR__
#define SK_GNUC_PREREQ(maj, min) ((__GNUC__ << 16) + __GNUC_MINOR__ >= ((maj) << 16) + (min))
#else
#define SK_GNUC_PREREQ(maj, min) 0
#endif

#if defined(__clang__) || SK_GNUC_PREREQ(3, 0)
#ifdef __MACH__
#define SK_Variant __attribute__((section("__DATA,.variant")))
#else
#define SK_Variant __attribute__((section(".variant")))
#endif
#endif

#endif

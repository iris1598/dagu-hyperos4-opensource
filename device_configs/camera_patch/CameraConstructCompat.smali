.class public final Lcom/xiaomi/compat/camera2/CameraConstructCompat;
.super Ljava/lang/Object;
.source "CameraConstructCompat.java"


# direct methods
.method private constructor <init>()V
    .registers 1

    .line 1
    invoke-direct {p0}, Ljava/lang/Object;-><init>()V

    .line 2
    .line 3
    .line 4
    return-void
    .line 5
    .line 6
    .line 7
    .line 8
    .line 9
    .line 10
    .line 11
    .line 12
    .line 13
    .line 14
    .line 15
    .line 16
    .line 17
.end method

.method public static getCaptureRequestBuilder(Landroid/hardware/camera2/impl/CameraMetadataNative;ZILjava/lang/String;Ljava/util/Set;)Landroid/hardware/camera2/CaptureRequest$Builder;
    .registers 12
    .annotation system Ldalvik/annotation/Signature;
        value = {
            "(",
            "Landroid/hardware/camera2/impl/CameraMetadataNative;",
            "ZI",
            "Ljava/lang/String;",
            "Ljava/util/Set<",
            "Ljava/lang/String;",
            ">;)",
            "Landroid/hardware/camera2/CaptureRequest$Builder;"
        }
    .end annotation

    .line 1
    new-instance v6, Landroid/hardware/camera2/CaptureRequest$Builder;

    .line 2
    .line 3
    move-object v0, v6

    .line 4
    move-object v1, p0

    .line 5
    move v2, p1

    .line 6
    move v3, p2

    .line 7
    move-object v4, p3

    .line 8
    move-object v5, p4

    .line 9
    invoke-direct/range {v0 .. v5}, Landroid/hardware/camera2/CaptureRequest$Builder;-><init>(Landroid/hardware/camera2/impl/CameraMetadataNative;ZILjava/lang/String;Ljava/util/Set;)V

    .line 10
    .line 11
    .line 12
    return-object v6
    .line 13
    .line 14
    .line 15
    .line 16
    .line 17
    .line 18
    .line 19
    .line 20
    .line 21
    .line 22
    .line 23
    .line 24
    .line 25
    .line 26
    .line 27
    .line 28
    .line 29
    .line 30
    .line 31
    .line 32
    .line 33
    .line 34
    .line 35
    .line 36
    .line 37
    .line 38
    .line 39
    .line 40
    .line 41
    .line 42
    .line 43
    .line 44
    .line 45
    .line 46
    .line 47
    .line 48
    .line 49
    .line 50
    .line 51
    .line 52
    .line 53
    .line 54
    .line 55
    .line 56
    .line 57
    .line 58
    .line 59
    .line 60
    .line 61
    .line 62
    .line 63
    .line 64
    .line 65
    .line 66
    .line 67
    .line 68
    .line 69
    .line 70
    .line 71
    .line 72
    .line 73
    .line 74
    .line 75
    .line 76
    .line 77
    .line 78
    .line 79
    .line 80
    .line 81
    .line 82
    .line 83
    .line 84
    .line 85
    .line 86
    .line 87
    .line 88
    .line 89
    .line 90
    .line 91
    .line 92
    .line 93
    .line 94
    .line 95
    .line 96
    .line 97
    .line 98
    .line 99
    .line 100
    .line 101
    .line 102
    .line 103
    .line 104
    .line 105
    .line 106
    .line 107
    .line 108
    .line 109
    .line 110
    .line 111
    .line 112
    .line 113
    .line 114
    .line 115
    .line 116
    .line 117
    .line 118
    .line 119
    .line 120
    .line 121
    .line 122
    .line 123
    .line 124
    .line 125
    .line 126
    .line 127
    .line 128
    .line 129
    .line 130
    .line 131
    .line 132
    .line 133
    .line 134
    .line 135
    .line 136
    .line 137
    .line 138
    .line 139
    .line 140
    .line 141
    .line 142
    .line 143
    .line 144
    .line 145
    .line 146
    .line 147
    .line 148
    .line 149
    .line 150
    .line 151
    .line 152
    .line 153
    .line 154
    .line 155
    .line 156
    .line 157
    .line 158
    .line 159
    .line 160
    .line 161
    .line 162
    .line 163
    .line 164
    .line 165
    .line 166
    .line 167
    .line 168
    .line 169
    .line 170
    .line 171
    .line 172
    .line 173
    .line 174
    .line 175
    .line 176
    .line 177
    .line 178
    .line 179
    .line 180
    .line 181
    .line 182
    .line 183
    .line 184
    .line 185
    .line 186
    .line 187
    .line 188
    .line 189
    .line 190
    .line 191
    .line 192
    .line 193
    .line 194
    .line 195
    .line 196
    .line 197
    .line 198
    .line 199
    .line 200
    .line 201
    .line 202
    .line 203
    .line 204
    .line 205
    .line 206
    .line 207
    .line 208
    .line 209
    .line 210
    .line 211
    .line 212
    .line 213
    .line 214
    .line 215
    .line 216
    .line 217
    .line 218
    .line 219
    .line 220
    .line 221
    .line 222
    .line 223
    .line 224
    .line 225
    .line 226
    .line 227
    .line 228
    .line 229
    .line 230
    .line 231
    .line 232
    .line 233
    .line 234
    .line 235
    .line 236
    .line 237
    .line 238
    .line 239
    .line 240
    .line 241
    .line 242
    .line 243
    .line 244
    .line 245
    .line 246
    .line 247
    .line 248
    .line 249
    .line 250
    .line 251
    .line 252
    .line 253
    .line 254
    .line 255
    .line 256
    .line 257
    .line 258
    .line 259
    .line 260
    .line 261
    .line 262
    .line 263
    .line 264
    .line 265
    .line 266
    .line 267
    .line 268
    .line 269
    .line 270
    .line 271
    .line 272
    .line 273
    .line 274
    .line 275
    .line 276
    .line 277
    .line 278
    .line 279
    .line 280
    .line 281
    .line 282
    .line 283
    .line 284
    .line 285
    .line 286
    .line 287
    .line 288
    .line 289
    .line 290
    .line 291
    .line 292
    .line 293
    .line 294
    .line 295
    .line 296
    .line 297
    .line 298
    .line 299
    .line 300
    .line 301
    .line 302
    .line 303
    .line 304
    .line 305
    .line 306
    .line 307
    .line 308
    .line 309
    .line 310
    .line 311
    .line 312
    .line 313
    .line 314
    .line 315
    .line 316
    .line 317
    .line 318
    .line 319
    .line 320
    .line 321
    .line 322
    .line 323
    .line 324
    .line 325
    .line 326
    .line 327
    .line 328
    .line 329
    .line 330
    .line 331
    .line 332
    .line 333
    .line 334
    .line 335
    .line 336
    .line 337
    .line 338
    .line 339
    .line 340
    .line 341
    .line 342
    .line 343
    .line 344
    .line 345
    .line 346
    .line 347
    .line 348
    .line 349
    .line 350
    .line 351
    .line 352
    .line 353
    .line 354
    .line 355
    .line 356
    .line 357
    .line 358
    .line 359
    .line 360
    .line 361
    .line 362
    .line 363
    .line 364
    .line 365
    .line 366
    .line 367
    .line 368
    .line 369
    .line 370
    .line 371
    .line 372
    .line 373
    .line 374
    .line 375
    .line 376
    .line 377
    .line 378
    .line 379
    .line 380
    .line 381
    .line 382
    .line 383
    .line 384
    .line 385
    .line 386
    .line 387
    .line 388
    .line 389
    .line 390
    .line 391
    .line 392
    .line 393
    .line 394
    .line 395
    .line 396
    .line 397
    .line 398
    .line 399
    .line 400
    .line 401
    .line 402
    .line 403
    .line 404
    .line 405
    .line 406
    .line 407
    .line 408
    .line 409
    .line 410
    .line 411
    .line 412
    .line 413
    .line 414
    .line 415
    .line 416
    .line 417
    .line 418
    .line 419
    .line 420
    .line 421
    .line 422
    .line 423
    .line 424
    .line 425
    .line 426
    .line 427
    .line 428
    .line 429
    .line 430
    .line 431
    .line 432
    .line 433
    .line 434
    .line 435
    .line 436
    .line 437
    .line 438
    .line 439
    .line 440
    .line 441
    .line 442
    .line 443
    .line 444
    .line 445
    .line 446
    .line 447
    .line 448
    .line 449
    .line 450
    .line 451
    .line 452
    .line 453
    .line 454
    .line 455
    .line 456
    .line 457
    .line 458
    .line 459
    .line 460
    .line 461
    .line 462
    .line 463
    .line 464
    .line 465
    .line 466
    .line 467
    .line 468
.end method

.method public static getStreamConfigurationMap([Landroid/hardware/camera2/params/StreamConfiguration;[Landroid/hardware/camera2/params/StreamConfigurationDuration;[Landroid/hardware/camera2/params/StreamConfigurationDuration;[Landroid/hardware/camera2/params/StreamConfiguration;[Landroid/hardware/camera2/params/StreamConfigurationDuration;[Landroid/hardware/camera2/params/StreamConfigurationDuration;[Landroid/hardware/camera2/params/StreamConfiguration;[Landroid/hardware/camera2/params/StreamConfigurationDuration;[Landroid/hardware/camera2/params/StreamConfigurationDuration;[Landroid/hardware/camera2/params/StreamConfiguration;[Landroid/hardware/camera2/params/StreamConfigurationDuration;[Landroid/hardware/camera2/params/StreamConfigurationDuration;[Landroid/hardware/camera2/params/HighSpeedVideoConfiguration;Landroid/hardware/camera2/params/ReprocessFormatsMap;Z)Landroid/hardware/camera2/params/StreamConfigurationMap;
    .registers 39

    const-class v0, Landroid/hardware/camera2/params/StreamConfigurationMap;

    const-class v20, [Landroid/hardware/camera2/params/StreamConfiguration;

    const-class v21, [Landroid/hardware/camera2/params/StreamConfigurationDuration;

    const-class v4, [Landroid/hardware/camera2/params/HighSpeedVideoConfiguration;

    const-class v3, Landroid/hardware/camera2/params/ReprocessFormatsMap;

    sget-object v22, Ljava/lang/Boolean;->TYPE:Ljava/lang/Class;

    sget v23, Landroid/os/Build$VERSION;->SDK_INT:I

    const/16 v19, 0x23

    const/16 v18, 0x0

    const/4 v5, 0x1

    const/16 v17, 0x2

    const/16 v16, 0x3

    const/4 v15, 0x4

    const/4 v14, 0x5

    const/4 v13, 0x6

    const/4 v12, 0x7

    const/16 v11, 0x8

    const/16 v10, 0x9

    const/16 v9, 0xa

    const/16 v8, 0xb

    const/16 v7, 0xc

    const/16 v6, 0xd

    move/from16 v1, v23

    move/from16 v2, v19

    if-le v1, v2, :cond_a16_skip

    const/16 v1, 0x15

    new-array v1, v1, [Ljava/lang/Class;

    aput-object v20, v1, v18

    aput-object v21, v1, v5

    aput-object v21, v1, v17

    aput-object v20, v1, v16

    aput-object v21, v1, v15

    aput-object v21, v1, v14

    aput-object v20, v1, v13

    aput-object v21, v1, v12

    aput-object v21, v1, v11

    aput-object v20, v1, v10

    aput-object v21, v1, v9

    aput-object v21, v1, v8

    aput-object v20, v1, v7

    aput-object v21, v1, v6

    const/16 v2, 0xe

    aput-object v21, v1, v2

    const/16 v2, 0xf

    aput-object v20, v1, v2

    const/16 v2, 0x10

    aput-object v21, v1, v2

    const/16 v2, 0x11

    aput-object v21, v1, v2

    const/16 v2, 0x12

    aput-object v4, v1, v2

    const/16 v2, 0x13

    aput-object v3, v1, v2

    const/16 v2, 0x14

    aput-object v22, v1, v2

    goto :goto_ctor

    :cond_a16_skip
    invoke-static {}, Lcom/xiaomi/compat/camera2/CameraConstructCompat;->isAndroidU()Z

    move-result v1

    if-eqz v1, :cond_legacy

    const/16 v1, 0x12

    new-array v1, v1, [Ljava/lang/Class;

    aput-object v20, v1, v18

    aput-object v21, v1, v5

    aput-object v21, v1, v17

    aput-object v20, v1, v16

    aput-object v21, v1, v15

    aput-object v21, v1, v14

    aput-object v20, v1, v13

    aput-object v21, v1, v12

    aput-object v21, v1, v11

    aput-object v20, v1, v10

    aput-object v21, v1, v9

    aput-object v21, v1, v8

    aput-object v20, v1, v7

    aput-object v21, v1, v6

    const/16 v2, 0xe

    aput-object v21, v1, v2

    const/16 v2, 0xf

    aput-object v4, v1, v2

    const/16 v2, 0x10

    aput-object v3, v1, v2

    const/16 v2, 0x11

    aput-object v22, v1, v2

    goto :goto_ctor

    :cond_legacy
    const/16 v1, 0xf

    new-array v1, v1, [Ljava/lang/Class;

    aput-object v20, v1, v18

    aput-object v21, v1, v5

    aput-object v21, v1, v17

    aput-object v20, v1, v16

    aput-object v21, v1, v15

    aput-object v21, v1, v14

    aput-object v20, v1, v13

    aput-object v21, v1, v12

    aput-object v21, v1, v11

    aput-object v20, v1, v10

    aput-object v21, v1, v9

    aput-object v21, v1, v8

    aput-object v4, v1, v7

    aput-object v3, v1, v6

    const/16 v2, 0xe

    aput-object v22, v1, v2

    :goto_ctor
    const/4 v2, 0x0

    :try_start_81
    invoke-virtual {v0, v1}, Ljava/lang/Class;->getDeclaredConstructor([Ljava/lang/Class;)Ljava/lang/reflect/Constructor;

    move-result-object v0

    if-nez v0, :cond_8f

    const-string v0, "CameraConstructCompat"

    const-string v1, "Failed to construct config map: null ctor"

    invoke-static {v0, v1}, Landroid/util/Log;->w(Ljava/lang/String;Ljava/lang/String;)I

    return-object v2

    :cond_8f
    invoke-virtual {v0, v5}, Ljava/lang/reflect/AccessibleObject;->setAccessible(Z)V

    move/from16 v1, v23

    move/from16 v3, v19

    if-le v1, v3, :cond_new_u

    const/16 v1, 0x15

    new-array v1, v1, [Ljava/lang/Object;

    aput-object p0, v1, v18

    aput-object p1, v1, v5

    aput-object p2, v1, v17

    aput-object p3, v1, v16

    aput-object p4, v1, v15

    aput-object p5, v1, v14

    aput-object p6, v1, v13

    aput-object p7, v1, v12

    aput-object p8, v1, v11

    aput-object p9, v1, v10

    aput-object p10, v1, v9

    aput-object p11, v1, v8

    aput-object v2, v1, v7

    aput-object v2, v1, v6

    const/16 v3, 0xe

    aput-object v2, v1, v3

    const/16 v3, 0xf

    aput-object v2, v1, v3

    const/16 v3, 0x10

    aput-object v2, v1, v3

    const/16 v3, 0x11

    aput-object v2, v1, v3

    const/16 v3, 0x12

    aput-object p12, v1, v3

    const/16 v3, 0x13

    aput-object p13, v1, v3

    invoke-static/range {p14 .. p14}, Ljava/lang/Boolean;->valueOf(Z)Ljava/lang/Boolean;

    move-result-object v3

    const/16 v4, 0x14

    aput-object v3, v1, v4

    invoke-virtual {v0, v1}, Ljava/lang/reflect/Constructor;->newInstance([Ljava/lang/Object;)Ljava/lang/Object;

    move-result-object v0

    goto :goto_fd

    :cond_new_u
    invoke-static {}, Lcom/xiaomi/compat/camera2/CameraConstructCompat;->isAndroidU()Z

    move-result v1

    if-eqz v1, :cond_d1

    const/16 v1, 0x12

    new-array v1, v1, [Ljava/lang/Object;

    aput-object p0, v1, v18

    aput-object p1, v1, v5

    aput-object p2, v1, v17

    aput-object p3, v1, v16

    aput-object p4, v1, v15

    aput-object p5, v1, v14

    aput-object p6, v1, v13

    aput-object p7, v1, v12

    aput-object p8, v1, v11

    aput-object p9, v1, v10

    aput-object p10, v1, v9

    aput-object p11, v1, v8

    aput-object v2, v1, v7

    aput-object v2, v1, v6

    const/16 v3, 0xe

    aput-object v2, v1, v3

    const/16 v3, 0xf

    aput-object p12, v1, v3

    const/16 v3, 0x10

    aput-object p13, v1, v3

    invoke-static/range {p14 .. p14}, Ljava/lang/Boolean;->valueOf(Z)Ljava/lang/Boolean;

    move-result-object v3

    const/16 v4, 0x11

    aput-object v3, v1, v4

    invoke-virtual {v0, v1}, Ljava/lang/reflect/Constructor;->newInstance([Ljava/lang/Object;)Ljava/lang/Object;

    move-result-object v0

    goto :goto_fd

    :cond_d1
    const/16 v1, 0xf

    new-array v1, v1, [Ljava/lang/Object;

    aput-object p0, v1, v18

    aput-object p1, v1, v5

    aput-object p2, v1, v17

    aput-object p3, v1, v16

    aput-object p4, v1, v15

    aput-object p5, v1, v14

    aput-object p6, v1, v13

    aput-object p7, v1, v12

    aput-object p8, v1, v11

    aput-object p9, v1, v10

    aput-object p10, v1, v9

    aput-object p11, v1, v8

    aput-object p12, v1, v7

    aput-object p13, v1, v6

    invoke-static/range {p14 .. p14}, Ljava/lang/Boolean;->valueOf(Z)Ljava/lang/Boolean;

    move-result-object v3

    const/16 v4, 0xe

    aput-object v3, v1, v4

    invoke-virtual {v0, v1}, Ljava/lang/reflect/Constructor;->newInstance([Ljava/lang/Object;)Ljava/lang/Object;

    move-result-object v0

    :goto_fd
    check-cast v0, Landroid/hardware/camera2/params/StreamConfigurationMap;
    :try_end_ff
    .catch Ljava/lang/NoSuchMethodException; {:try_start_81 .. :try_end_ff} :catch_100
    .catch Ljava/lang/IllegalAccessException; {:try_start_81 .. :try_end_ff} :catch_100
    .catch Ljava/lang/reflect/InvocationTargetException; {:try_start_81 .. :try_end_ff} :catch_100
    .catch Ljava/lang/InstantiationException; {:try_start_81 .. :try_end_ff} :catch_100

    return-object v0

    :catch_100
    move-exception v0

    const-string v1, "CameraConstructCompat"

    const-string v3, "Failed to construct config map. "

    invoke-static {v1, v3, v0}, Landroid/util/Log;->w(Ljava/lang/String;Ljava/lang/String;Ljava/lang/Throwable;)I

    return-object v2
.end method

.method private static isAndroidU()Z
    .registers 2

    .line 1
    sget v0, Landroid/os/Build$VERSION;->SDK_INT:I

    .line 2
    .line 3
    const/16 v1, 0x21

    .line 4
    .line 5
    if-gt v0, v1, :cond_f

    .line 6
    .line 7
    if-ne v0, v1, :cond_d

    .line 8
    .line 9
    sget v0, Landroid/os/Build$VERSION;->PREVIEW_SDK_INT:I

    .line 10
    .line 11
    if-lez v0, :cond_d

    .line 12
    .line 13
    goto :goto_f

    .line 14
    :cond_d
    const/4 v0, 0x0

    .line 15
    goto :goto_10

    .line 16
    :cond_f
    :goto_f
    const/4 v0, 0x1

    .line 17
    :goto_10
    return v0
.end method

#!/usr/bin/env Rscript
library(ggplot2)
library(viridis, quietly = TRUE)
library(dplyr, warn.conflicts = FALSE)

args <- commandArgs(trailingOnly = TRUE)

raw_table <- read.csv(
    file = paste(args[1], "_packet_loss.csv", sep = ""),
    stringsAsFactors = FALSE,
    strip.white = TRUE,
    colClasses =
        c("channel" = "character", "data" = "numeric", "accuracy" = "numeric",
         "bitflips" = "numeric", "sync_errors" = "numeric",
          "speed" = "numeric", "dropped" = "numeric")
)

raw_table.labels <- c(channel = "#channel")

table <- raw_table %>%
    filter(speed != Inf) %>%
    mutate( data = data * as.numeric(channel))

background_thickness <- 0.3

accuracy_plot <- ggplot() +
        geom_line(data = table, size = 1,
                  aes(x = data, y = accuracy, col = channel)) +
        labs(x = "Data Segment Size [bit]", y = "Accuracy [rate]", color = "#channels") +
        ylim(0, 1) +
        scale_color_viridis(discrete = TRUE, option = "C", direction = -1) +
        theme_minimal() +
        theme(text = element_text(size = 20))

ggsave(paste(args[1], "_accuracy.pdf", sep = ""),
       accuracy_plot, height = 7, width = 14, device = cairo_pdf)

speed_plot <- ggplot() +
        geom_line(data = table, size = 1,
                  aes(x = data, y = speed, col = channel)) +
        labs(x = "Data Segment Size [bit]", y = "Speed [KiB/s]", color = "#channels") +
        scale_color_viridis(discrete = TRUE, option = "C", direction = -1) +
        theme_minimal() +
        theme(text = element_text(size = 20))

#ggsave(paste(args[1], "_speed.pdf", sep = ""),
#       speed_plot, heigh = 7, width = 14, device = cairo_pdf)


bitflip_plot <- ggplot(data = table) +
        geom_line(size = background_thickness,
                  aes(x = data, y = bitflips, col = channel), alpha = 0.5) +
        labs(x = "Data Segment Size [bit]",
             y = "Synchronization Errors[rate]",
             color = "#channels") +
        geom_smooth(method = "gam",
                    formula = y ~ poly(x, 1),
                    size = 1.5, se = FALSE,
                    aes(x = data, y = bitflips, col = channel)) + 
        ylim(0, 1) +
        scale_color_viridis(discrete = TRUE, option = "C", direction = -1, alpha = 1) +
        theme_minimal() +
        theme(text = element_text(size = 20))

ggsave(paste(args[1], "_bitflip.pdf", sep = ""),
   bitflip_plot, height = 7, width = 14, device = cairo_pdf)

sync_error_plot <- ggplot(data = table) +
        geom_line(size = background_thickness,
                  aes(x = data, y = sync_errors, col = channel), alpha = 0.5) +
        labs(x = "Data Segment Size [bit]",
             y = "Synchronization Errors[rate]",
             color = "#channels") +
        ylim(0, 1) +
        geom_smooth(method = "gam",
                    formula = y ~ poly(x, 2),
                    size = 1.5, se = FALSE,
                    aes(x = data, y = sync_errors, col = channel)) + 
        scale_color_viridis(discrete = TRUE, option = "C", direction = -1, alpha = 1) +
        theme_minimal() +
        theme(text = element_text(size = 20))

ggsave(paste(args[1], "_sync_error.pdf", sep = ""),
   sync_error_plot, height = 7, width = 14, device = cairo_pdf)

dropped_plot <- ggplot() +
        geom_line(data = table, size = 1,
                  aes(x = data, y = dropped, col = channel)) +
        labs(x = "Data Segment Size [bit]", y = "Dropped Packages[rate]", color = "#channels") +
        scale_color_viridis(discrete = TRUE, option = "C", direction = -1) +
        ylim(0, 1) +
        theme_minimal() +
        theme(text = element_text(size = 20))

ggsave(paste(args[1], "_dropped.pdf", sep = ""),
   dropped_plot, height = 7, width = 14, device = cairo_pdf)

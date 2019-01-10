#!/usr/bin/env Rscript
library(purrr)
library(ggplot2)
library(viridis, quietly = TRUE)
library(dplyr, warn.conflicts = FALSE)

receiver_trace <- read.csv(
    file = "receiver_trace.csv",
    stringsAsFactors = FALSE,
    strip.white = TRUE,
    colClasses = c("t" = "numeric", "e" = "character")
)

sender_trace <- read.csv(
    file = "sender_trace.csv",
    stringsAsFactors = FALSE,
    strip.white = TRUE,
    colClasses = c("t" = "numeric", "e" = "character")
)


#first_success_tsc <- max( (receiver_trace %>% filter(e == "n"))$t ) - 2000000
#first_success_tsc <- min(tail(receiver_trace %>% filter(e == "n"), 300 * scaling)$t)
first_success_tsc <- 0


receiver_trace <- receiver_trace %>% filter(first_success_tsc < t)

sender_trace <- sender_trace %>%
    filter(min(receiver_trace$t) < t) %>%
    filter(e == "n") %>%
    mutate(e = "a")


min_timestamp <- min(c(receiver_trace$t, sender_trace$t))
receiver_trace <- receiver_trace %>%
    mutate(t = t - min_timestamp)

sender_trace <- sender_trace %>%
    mutate(t = t - min_timestamp)

print(length(sender_trace$t))
print(length(receiver_trace$t))

trace <- rbind(receiver_trace, sender_trace)

trace_plot <- ggplot() +
    geom_point(data = trace, aes(x = t, y = e, shape = e, color = e)) +
    scale_y_discrete(limits = c("n", "s", "b", "a"),
                     labels = c("success", "sync error", "bitflip", "ack")) +
    ylab("Event") +
    xlab("Tick") +
    scale_color_viridis(discrete = TRUE, option = "C", direction = -1) +
    theme_minimal() +
    theme(text = element_text(size = 20), legend.position = "none")
    
ggsave("trace.pdf", trace_plot, height = 2, width = 14, device = cairo_pdf)
